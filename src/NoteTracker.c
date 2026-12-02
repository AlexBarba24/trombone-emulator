// Tracks which Note is played, and how long.

#include <stdint.h>
#include <xmc_uart.h>

#include "NoteTracker.h"
#include "NoteDef.h"
#include "TimeHandler.h"

#include "LCD_control.h"

#include "audio.h"
#include "stepper.h"


#define MAX_PRESSED_NOTES 5
#define MAX_NOTE_EVENTS 30
#define HOLDTIME_THRESHOLD 10

// List of the currently pressed notes.
Note pressed_notes[MAX_PRESSED_NOTES];

// Number of currently pressed notes.
int num_pressed = 0;

// Timestamp when the main Note started.
static uint32_t main_note_start = 0;

// Whether the currently tracked main note has invoked the other systems. We use
// this variable to know if we need to invoke the other systems when the main 
// note has been stopped, since they had previously been invoked that the note 
// has been started.
static bool main_note_invoked = false;

typedef enum
{
    NOTE_EVENTTYPE_PRESSED,
    NOTE_EVENTTYPE_RELEASED,
    NOTE_EVENTTYPE_NONE
} NoteEventType;

typedef struct
{
    Note note;
    NoteEventType event_type;
} NoteEvent;

// #define MAX_NOTE_EVENTS 30
// NoteEvent events[MAX_NOTE_EVENTS];
// int num_events = 0;

// Circular buffer with a read and write index for the main thread to read 
// events and UART interrupts to write events.
static volatile NoteEvent events[MAX_NOTE_EVENTS];

static volatile int event_write_idx = 0;
static volatile int event_read_idx = 0;


static void register_event(
    NoteEventType event_type,
    Note note)
{
    const int next_write_idx = (event_write_idx + 1) % MAX_NOTE_EVENTS;

    // The circular buffer is full, we can't add anymore events.
    if(next_write_idx == event_read_idx)
    {       
        // Note sure what to do about this... simply ignore for now
        return;
    }

    // Write a new event

    volatile NoteEvent *new_event = &events[event_write_idx];
    new_event->event_type = event_type;
    new_event->note = note;

    event_write_idx = next_write_idx;
    // new_event->note = note;
}


/**
 * @brief Scans the pressed notes array to find if a Note is pressed. If it is,
 * returns the index of the note. Returns -1 if the note is not pressed.
 * 
 * @param n Note to query.

 * @return `int` Index in `pressed_notes` if note is pressed, -1 if it is not.
 */
static int find_pressed_note(Note n)
{
    for(int i = 0; i < num_pressed; ++i)
    {
        if(n == pressed_notes[i]) { return i; }
    }

    return -1;
}

/**
 * @brief Removes the Note at an index in the pressed Note array, shifting 
 * subsequent elements.
 * 
 * @param idx Index to erase.
 */
static void erase_note_from_arr(int idx)
{
   if (idx < 0 || idx >= num_pressed) { return; }

    for (int i = idx; i < num_pressed - 1; ++i)
    {
        pressed_notes[i] = pressed_notes[i + 1];
    }

    --num_pressed;
}

/**
 * @brief Adds a note to the `pressed_notes` array, shifting each element 
 * forward and adding the new Note at the front.
 * 
 * @param n Note to add.
 */
static void add_note_to_arr(Note n)
{
    if (num_pressed == MAX_PRESSED_NOTES) { return; }

    // We need to iterate backwards and copy forward so we do not delete Notes.
    for (int i = num_pressed; i > 0; --i)
    {
        pressed_notes[i] = pressed_notes[i - 1];
    }

    pressed_notes[0] = n;
    ++num_pressed;
}

static void invoke_noteon_callbacks(void)
{
    const Note note = pressed_notes[0];

    main_note_invoked = true;
    startNote(note, main_note_start);
    play_note(note);
    stepper_move_note(note);
}

static void invoke_noteoff_callbacks(void)
{
    // If the main note was not invoked, we do not need to notify the other
    // systems, we simply do nothing.
    if(!main_note_invoked) { return; }

    main_note_invoked = false;
    endNote();
    note_off();
}

/**
 * @brief Called when there is a new main Note that has started.
 *
 * Main Note lives at the 0th idx of the `pressed_notes` arr.
 */
static void main_note_started()
{
    // Save the time when this Note has started.
    main_note_start = TimeHandler_get_timestamp();
}

/**
 * @brief Called when the main Note is being stopped.
 *
 * Main Note lives at the 0th idx of the `pressed_notes` arr. Does not modify 
 * the array, if the main Note should be erased after stopped, that must be 
 * handled by caller.
 */
static void main_note_stopped()
{
    // Calculate the length the main Note was played.
    // const int main_note_length = TimeHandler_calc_interval(
    //     main_note_start,
    //     TimeHandler_get_timestamp());

    invoke_noteoff_callbacks();
}

/**
 * @brief Called when a Note has been pressed.
 * 
 * @param n Pressed Note.
 */
static void on_note_press(Note n)
{
    if (n == NOTE_NONE || num_pressed == MAX_PRESSED_NOTES) { return; }

    // Ignore notes that are already pressed. Not sure how this could happen,
    // but in case it does?
    if (find_pressed_note(n) != -1) { return; }

    // Stop the current main note if one exists.
    if (num_pressed != 0)
    {
        main_note_stopped();
    }

    // Insert the new note at the front.
    add_note_to_arr(n);

    // Start the new main note, which is at the 0th index now.
    main_note_started();
}

/**
 * @brief Called when a Note has been released.
 */
static void on_note_depress(Note n)
{
    if (n == NOTE_NONE || num_pressed == 0) { return; }

    const int note_idx = find_pressed_note(n);

    if (note_idx < 0) { return; }

    // If we're releasing the main note, flag that it has stopped.
    if (note_idx == 0)
    {
        main_note_stopped();
    }

    erase_note_from_arr(note_idx);

    // Start a new main note only if the previous main note
    // was released and another note is still pressed.
    if (note_idx == 0 && num_pressed != 0)
    {
        main_note_started();
    }

}


int NoteTracker_init()
{
    NVIC_ClearPendingIRQ(USIC0_0_IRQn);
    NVIC_EnableIRQ(USIC0_0_IRQn);
    return 0;
}

void NoteTracker_update(void)
{
    // Consume events until we've read each added event. This will work even if
    // an interrupt adds an event while we're reading.
    while(event_read_idx != event_write_idx)
    {
        // This is "Direct Memory Barrier". We need to do this here so that 
        // we do not read the event before the while loop check executes
        __DMB();

        // Copy the event instead of storing a pointer to it so that we have 
        // the data here, and after advancing the event_read_idx later in the 
        // function the ISR can freely write the event at this index without 
        // modifying the data we're about to read.
        const NoteEvent event = events[event_read_idx];

        // We need to blocking here to enforce reading an event BEFORE the read
        // index is updated. If an interrupt happens in between some special
        // compiler ordered events, we can have syncronization issues.
        __DMB();

        event_read_idx = (event_read_idx + 1) % MAX_NOTE_EVENTS;

        if(event.event_type == NOTE_EVENTTYPE_PRESSED)
        {
            on_note_press(event.note);
        }
        else if(event.event_type == NOTE_EVENTTYPE_RELEASED)
        {
            on_note_depress(event.note);
        }

    }

    // If we have notes pressed (which means we have a main note) and we have 
    // not invoked the main note yet.
    if(num_pressed != 0 && !main_note_invoked)
    {
        const uint32_t main_note_holdtime = 
        TimeHandler_calc_interval(
            main_note_start, 
            TimeHandler_get_timestamp());   

        if(main_note_holdtime >= HOLDTIME_THRESHOLD)
        {
            invoke_noteon_callbacks();
        }
    }

}

/**
 * @brief ISR when a UART transaction is received.
 */
void USIC0_0_IRQHandler(void)
{
    XMC_UART_CH_ClearStatusFlag(
        XMC_UART0_CH1,
        XMC_UART_CH_STATUS_FLAG_RECEIVE_INDICATION
    );

    const uint8_t received_UART_byte = 
        (uint8_t)XMC_UART_CH_GetReceivedData(XMC_UART0_CH1);

    // Ignore any "system real-time" messages as they don't have anything to do
    // with note presses.
    if (received_UART_byte >= 0xF8) { return; }

    // if(debug_count < 256)
    // {
    //     debug_bytes[debug_count++] = received_UART_byte;
    // }

    // MIDI sends two types of bytes: Status and Data bytes. Status bytes 
    // specify what message is being transmitted, while Data bytes are the data
    // of such message.

    // Status bytes can come in three categories: 
    //  - Channel messages: Specifies the MIDI command and channel of this 
    //      message. We only care about 0x90(Note on/off depending on the 
    //      velocity) and 0x80 (Note explicit off) 
    //  - System Real-time: Communicates time sensitive informaiton independent
    //      of channel. Their transactions do not contain data bytes, they are 
    //      single byte transactions.
    //  - System Common: Device specific messages? We aren't really encountering
    //      these but I think we need to handle them just in case they come up
    //      as they can pop up between note transactions.

    // The most recent channel status byte we received. This is important when
    // we received running status transmissions that rely on the previously 
    // communicated status.
    static uint8_t running_status = 0;

    // The bytes received during this MIDI transaction.
    static uint8_t data_bytes[2];

    // Number of bytes received during this MIDI transaction.
    static uint8_t data_count = 0;

    // If the received byte is a status byte (Status byte has the 8th bit as 1)
    if (received_UART_byte & 0x80)
    {
        data_count = 0;

        // Anything above 0xF0 is a System Common and SysEx message? Those 
        // cancel our running status.
        if (received_UART_byte >= 0xF0)
        {
            running_status = 0;
            return;
        }

        // We have successfully received a new running status byte, update it.
        running_status = received_UART_byte;
        return;
    }

    // Ignore data bytes if we have no valid running status.
    if (running_status == 0) { return; }

    // If we get here, we have a valid running status and our received byte is
    // a Data byte.

    // Get the command of the running status, we're ignoring channel... :)
    const uint8_t command = running_status & 0xF0;

    // We only care about Note on/off or Note explicit off commands.
    if (command != 0x90 && command != 0x80) { return; }

    // Add this data byte to the full transaction bytes.
    data_bytes[data_count++] = received_UART_byte;

    // Wait until both data bytes have been received.
    
    // We need to wait until we get the next data byte of this message.
    if (data_count < 2) { return; }

    // We have collected all the data bytes of this transaction, reset the 
    // counter for the next transaction.
    data_count = 0;

    // The note value of this message.
    const uint8_t note_val = data_bytes[0];

    // The velocity of this message.
    const uint8_t velocity = data_bytes[1];

    // If this note is out of range, we don't care about it.
    if (note_val < NOTE_FNAT_2 || note_val > NOTE_FNAT_4) { return; }

    // This is a valid note.

    // If this is an explicit Note off command or a Note on with 0 velocity.
    if (command == 0x80 || velocity == 0)
    {
        // on_note_depress((Note)note_val);
        register_event(
            NOTE_EVENTTYPE_RELEASED,
            (Note)note_val);
    }

    // This is a Note on command with non zero velocity.
    else
    {
        // on_note_press((Note)note_val);
        register_event(
            NOTE_EVENTTYPE_PRESSED,
            (Note)note_val);
    }
};