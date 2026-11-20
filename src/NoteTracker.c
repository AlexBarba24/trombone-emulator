// Tracks which Note is played, and how long.

#ifndef NOTETRACKER_H
#define NOTETRACKER_H

#include <stdint.h>
#include <xmc_uart.h>

#include "NoteTracker.h"
#include "NoteDef.h"
#include "TimeHandler.h"


// The note currently being played. NOTE_NONE if no note is played.
static Note note_being_played = NOTE_NONE;

// The starting timestamp of the note being played, 0 if there is no Note being
// being played.
static uint32_t played_note_start = 0;


// Represents the types of data bytes that MIDI sends over a transcation. A 
// MIDI transaction consists of 3 bytes: Command -> Note -> Velocity. 
typedef enum
{
    MIDI_BYTETYPE_COMMAND,
    MIDI_BYTETYPE_NOTE,
    MIDI_BYTETYPE_VELOCITY
} MIDI_ByteType;

static void on_note_end()
{
    uint32_t note_length = TimeHandler_calc_interval(
        played_note_start,
        TimeHandler_get_timestamp());

    note_being_played = NOTE_NONE;

    // Trigger any event that needs to know when a note is finished being 
    // played. 
}

static void on_note_start(Note note)
{
    // If we're pressing a note when one is already being played.
    if(note_being_played != NOTE_NONE)
    {
        on_note_end();
    }

    note_being_played = note;
    played_note_start = TimeHandler_get_timestamp();

    // Trigger any event that needs to know when a note has begun being played.
}

int is_note_being_played()
{
    return note_being_played != NOTE_NONE;
}

int NoteTracker_init()
{
    NVIC_ClearPendingIRQ(USIC0_0_IRQn);
    NVIC_EnableIRQ(USIC0_0_IRQn);
    return 0;
}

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

    // This is a note pressed signal 
    if(received_UART_byte != 0)
    {
        // We don't care about this note being pressed.
        if(last_read_note == NOTE_NONE) { return; }

        on_note_start(last_read_note);    
        return;    
    }

    // If this is a note off signal.

    // The note being released is not the note we're currently tracking,
    // we don't care about it being released.
    if(last_read_note != note_being_played) { return; }

    on_note_end();
};



#endif
