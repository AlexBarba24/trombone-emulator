// Tracks which Note is played, and how long.

#ifndef NOTETRACKER_H
#define NOTETRACKER_H

#include <stdint.h>
#include <xmc_uart.h>

#include "NoteTracker.h"
#include "NoteDef.h"
#include "TimeHandler.h"

#define MAX_NOTES 5

// List of the currently pressed notes.
static Note pressed_notes[MAX_NOTES];

// Number of currently pressed notes.
static int num_pressed = 0;

// Timestamp when the main Note started.
static uint32_t main_note_start = 0;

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
    // Invalid idx.
    if(idx < 0 || idx >= num_pressed) { return; }

    // Index is at the end of the Array.
    if(idx == num_pressed - 1) 
    { 
        --num_pressed; 
        return;
    }

    for(int i = idx; i < num_pressed - 1; ++i)
    {
        pressed_notes[idx] = pressed_notes[idx + 1];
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
    if(num_pressed == MAX_NOTES) { return; }

    // Shift each Note forward by one to make room at the 0th idx.
    for(int i = 0; i < num_pressed; ++i)
    {
        pressed_notes[i + 1] = pressed_notes[i];
    }

    pressed_notes[0] = n;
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

    // Trigger any event that needs to know when a note has begun being played.
    // "MotorControl_on_note_start()"
    // "SpeakerControl_on_not_end(pressed_notes[0])"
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
    const int main_note_length = TimeHandler_calc_interval(
        main_note_start,
        TimeHandler_get_timestamp());

    (void)main_note_length; // Silence warnings for now.

    // Trigger any event that needs to know when a Note has ended
    // "LCDControl_on_note_end(pressed_notes[0], main_note_length)"
    // "SpeakerControl_on_note_end(pressed_notes[0], main_note_length)"
}

/**
 * @brief Called when a Note has been pressed.
 * 
 * @param n Pressed Note.
 */
static void on_note_press(Note n)
{
    // Either this is not a Note we care about or we don't have the capacity to
    // track any more Notes.
    if(n == NOTE_NONE || num_pressed == MAX_NOTES) { return; }

    // If there is a main Note already making noise, we want to flag that it has
    // ended as this new Note that is pressed will become the main Note.
    if(num_pressed != 0)
    {
        main_note_stopped();
        // We don't erase the main Note since it's still pressed, we just 
        // shift it back and insert the new main Note at the beginning.
    }

    // Inserts the new Note at the 0th index, becoming the main Note.
    add_note_to_arr(n);

    // The newly pressed Note is now at the front of the pressed Notes array.
    // We now flag that there is a new main Note being played.
    main_note_started();
}

/**
 * @brief Called when a Note has been released.
 */
static void on_note_depress(Note n)
{
    // Either this is not a Note we care about or there are no Notes being 
    // played.
    if(n == NOTE_NONE || num_pressed == 0) {}

    const int note_idx = find_pressed_note(n);

    // Invalid index, Note is not one we recognized being pressed.
    if(note_idx < 0 || note_idx >= MAX_NOTES) { return; }

    // This is a valid index, this Note is currently pressed.

    // If this is the main Note.
    if(note_idx == 0)
    {
        main_note_stopped();
    }

    erase_note_from_arr(note_idx);

    // If after erasing the main Note, there is still a Note being pressed, 
    // start it as the main Note.
    if(num_pressed != 0)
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

// Represents the types of data bytes that MIDI sends over a transcation. A 
// MIDI transaction consists of 3 bytes: Command -> Note -> Velocity. 
typedef enum
{
    MIDI_BYTETYPE_COMMAND,
    MIDI_BYTETYPE_NOTE,
    MIDI_BYTETYPE_VELOCITY
} MIDI_ByteType;

/**
 * @brief IRS when a UART transaction is received.
 */
void USIC0_0_IRQHandler(void)
{
    XMC_UART_CH_ClearStatusFlag(
        XMC_UART0_CH1,
        XMC_UART_CH_STATUS_FLAG_RECEIVE_INDICATION
    );

    static Note last_read_note = NOTE_NONE;
    static MIDI_ByteType next_expected_byte = MIDI_BYTETYPE_COMMAND;

    const uint8_t received_UART_byte = 
        (uint8_t)XMC_UART_CH_GetReceivedData(XMC_UART0_CH1);

    // If we are expecting a command byte.
    if(next_expected_byte == MIDI_BYTETYPE_COMMAND)
    {
        // Flag that we are now waiting for a Note byte next.
        next_expected_byte = MIDI_BYTETYPE_NOTE;
        return;
    }

    // If we are expecting a note byte.
    if(next_expected_byte == MIDI_BYTETYPE_NOTE)
    {
        next_expected_byte = MIDI_BYTETYPE_VELOCITY;

        // If the note being played is outside our range of notes.
        if(received_UART_byte < NOTE_FNAT_2 || 
            received_UART_byte > NOTE_FNAT_4) {  last_read_note = NOTE_NONE; }
        else { last_read_note = (Note)received_UART_byte; }
        return;
    }

    // We are expecting a velocity byte.

    // Flag that we are waiting for another command byte next as we are 
    // finished with this transaction.
    next_expected_byte = MIDI_BYTETYPE_COMMAND;

    // If the velocity is 0, this is a released Note.
    received_UART_byte == 0 ? 
        on_note_depress(last_read_note) : 
        on_note_press(last_read_note);
};



#endif
