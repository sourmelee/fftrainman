# The open world of the Finale

Audit snapshot: 2026-12-25, FFTrainman 0.0.36. An ENHANCEMENT for rebuilt chapters; no phone script uses it, and a dumped chapter plays as before.

In Android's Finale the party can go back into the places of all earlier chapters: 147 doors lead from its first part into them, three from the second, 150 lead back. The phone had one chapter file at a time. FFOracle keeps
the doors in its rebuilt files, and FFTrainman opens the other chapter's file at the door.

## What a script says

| Script | Meaning | On a phone |
| --- | --- | --- |
| variable 5:3 = N, then a map change | the map is one of chapter N | ignored |
| variable 5:2 = P | the page of banks 1, 3 and 4: 0 Dawn, 1 the chapters of light, 2 of darkness, 3 Dusk, 4 the Finale and after; 255 = the running chapter's own | ignored |
| gate 0x61, kind 3 or more | the story goes on in chapter N | the chapter ends |

`field::EventState` keeps the pages that are not turned up (`pages`) and swaps them (`turn_page`). `mfield::Field` stops at a door with the request `other_chapter`; the shell answers with `leave()` and
`arrive()` on the other chapter's field, or `stay()` when the file is not there (the door is then closed and a notice says which chapter is missing).

## Which files

`mshelf::Shelf` looks through the folder of the running chapter. A chapter before the Finale is taken only when its scripts have the ways back (`has_doors`): FFOracle writes the dumped chapters 1, 3, 4 and 5 a second time "with doors". These
files are for visits, not for playing through. The story of Finale 1 needs chapter 4's: the crane at Rusalka goes through Bard's maps.

## Flags of earlier chapters

Android never clears the shared pages, a phone clears banks 1 and 3 in each chapter. FFTrainman therefore keeps the clear save of each chapter (`saves/cleared_N.slot`) and lays them over each other per page when the Finale begins
(`mshelf::fill_pages`). Without them the pages are empty, and scenes of the earlier chapters may start again.

## Saves

`slotN.ftsave` version 5 adds the visited chapter and the pages. Versions 3 and 4 are read. Dusk starts from two saves, one of light and one of darkness (`msave::sources`, `fits`), as the phone's table asks.

## Evidence

Contracts: `trainman_mobile_saves_contracts`, `trainman_field_event_contracts`. The story probe with `--world FOLDER` crossed doors in both directions through all chapters (three free runs of Finale 1, up to 231 maps, no error); the game
program was checked by hand at one door: over, save there, load there, back.
