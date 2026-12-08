#ifndef NOTEDEF_H
#define NOTEDEF_H

// Definitions for Notes and their values

/**
 * @brief Definition for Note values, ranging between F2 to F4 chromatically.
 */
typedef enum {
  NOTE_NONE = 0,
  NOTE_FNAT_2 = 0x29,
  NOTE_GFLAT_2,
  NOTE_GNAT_2,
  NOTE_AFLAT_2,
  NOTE_ANAT_2,
  NOTE_BFLAT_2,
  NOTE_BNAT_2,
  NOTE_CNAT_3,
  NOTE_DFLAT_3,
  NOTE_DNAT_3,
  NOTE_EFLAT_3,
  NOTE_ENAT_3,
  NOTE_FNAT_3,
  NOTE_GFLAT_3,
  NOTE_GNAT_3,
  NOTE_AFLAT_3,
  NOTE_ANAT_3,
  NOTE_BFLAT_3,
  NOTE_BNAT_3,
  NOTE_CNAT_4,
  NOTE_DFLAT_4,
  NOTE_DNAT_4,
  NOTE_EFLAT_4,
  NOTE_ENAT_4,
  NOTE_FNAT_4,
  NOTE_FNAT_5 = 77,
  NOTE_GNAT_5 = 79,
  NOTE_ANAT_5 = 81,
  NOTE_BNAT_5 = 83,
  NOTE_CNAT_6 = 84,
  NOTE_DNAT_6 = 86
} Note;

// Number of notes we support.
#define NUM_NOTES = NOTE_FNAT_4 - NOTE_FNAT_2 + 1

#endif