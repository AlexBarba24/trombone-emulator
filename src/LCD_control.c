#include "LCD_control.h"
#include "LCD_music.h"
#include "TimeHandler.h"

typedef struct {
    uint8_t duration;
    bool dotted;
    uint32_t time;
} NoteDuration;

static volatile bool noteActive = false;
static volatile uint32_t noteStartTime = 0;
static uint16_t bpm = 120;
static volatile uint8_t currentDurationIndex = 0;


static NoteDuration durations[10] = {
    {sixteenthNote, false, 0},
    {sixteenthNote, true,  0},
    {eighthNote,    false, 0},
    {eighthNote,    true,  0},
    {quarterNote,   false, 0},
    {quarterNote,   true,  0},
    {halfNote,      false, 0},
    {halfNote,      true,  0},
    {wholeNote,     false, 0},
    {wholeNote,     true,  0}
};

// find length of notes based off bpm
void setTempo(uint16_t newBpm) { 
    if (newBpm == 0)
        return;
    bpm = newBpm;
    const uint8_t mults[10] = {
        2, 3, 4, 6, 8, 12, 16, 24, 32, 48
    };
    for (uint8_t i = 0; i < 10; i++) {
        durations[i].time = (7500U * mults[i]) / bpm;
    }
}

// find transitions between notes based off bpm
static uint8_t calculateDuration(uint32_t elapsedTime) {
    for (uint8_t i = 0; i < 9; i++) {
        uint32_t midpoint = (durations[i].time + durations[i + 1].time) / 2;
        if (elapsedTime < midpoint)
            return i;
    }
    return 9;
}

//start a new notes lifetime
void startNote(Note pitch, uint32_t time) {
    if (pitch == NOTE_NONE || noteActive) //ignore active notes
        return;
    noteActive = true; //note will now be updated
    noteStartTime = time; //record timestamp
    currentDurationIndex = 0; //start as undotted sixteenth note
    addNote(pitch, durations[0].duration, durations[0].dotted); //draw the note
}

//evolve a note currently being played
void updateNote() {
    if (!noteActive) // ignore old notes
        return;
    uint32_t time = TimeHandler_get_timestamp();
     //find length of the notes lifetime so far
    uint32_t elapsedTime = time - noteStartTime;

    //find the nearest fixed note length to the current notes lifetime
    uint8_t index = calculateDuration(elapsedTime);

    // if no change, do nothing
    if (index != currentDurationIndex) {
        currentDurationIndex = index;
        //else update the note to the nearest full note length (half, dotted half, etc)
        elapseNote(durations[index].duration, durations[index].dotted);
    }
}

//end a notes lifetime
void endNote() {
    if (!noteActive) // ignore old notes
        return;
    //make sure  note ends on correct length
    updateNote();

    //recolor completed note
    finishNote();
    //end the notes lifetime
    noteActive = false;
}