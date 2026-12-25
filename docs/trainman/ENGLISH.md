# English

FFTrainman shows the phone game in English with the texts of the Android version, taken from your own `main.obb` (ENHANCEMENT, opt-in; Japanese is the default).

## Use

1. Title > Story select > **Rebuild the lost chapters...**, then *English texts only* (some seconds) or the whole rebuild, which makes them too. The result is `english.ftlang` in your `game` folder.
2. Title > Options > Language: **English**. Without the file only FFTrainman's own menus are English ("menus only").

Saves are the same in both languages: names that the game gave are shown in the language in use, names that you chose stay.
The pack holds text of the game: do not share it.

## What is translated

Story and speakers of all chapters, dumped and rebuilt; places, items, spells, abilities, commands, jobs, monsters and their descriptions; menus, shops, messages, battle texts, the help book, name entry (Latin letters, up to nine).
Not translated: pictures with words (titles, the small captions on effects) and the names in the credits.

About 200 texts exist only on the phone, or need fewer letters there. They are our own translations (`data/phone_texts.json` in FFOracle), among them the whole help book: Android's explains a touch screen.

## How it works

`ffd/bridge/language.py` in FFOracle pairs both editions: Android holds the Japanese text of nearly every phone text beside its translations (1,946 of 1,946 story lines of the dumps, HIGH). The pack is keyed by a hash of the
Japanese text, so nothing in the chapter files changes. `trainman/language.hpp` looks a text up at the few places where it enters the engine:

| Text | Place |
|---|---|
| Story, speakers | `Field::fetch`, before names are filled in; `Field::set_message` breaks the lines anew at 37 half-width letters, three lines a page as always |
| Tables | `mdata::translate` after `read_tables` (descriptions at 36 letters) |
| `sysmes.dat` | `App::apply_language` |
| Battle texts, help | `Battle::setup`, `Menu::Menu` (help by whole topics) |
| Places | where they are drawn; saves keep the Japanese name |
| Members' names | `Field::change_language` and after a load; `msave` stores the Japanese name (ten bytes) |

**Verified behaviour does not change**: without a pack in use every function returns the Japanese text itself, and the comparison tools never load one (menus, shops, name entry, battles, fields and saves were compared again with 0.0.39: no difference).
For pictures in English the probes read `TRAINMAN_LANGUAGE=english.ftlang`. The story probe reaches the end of Chapters 1 and 5, Dragoon, Memorist, Dancer, Paladin, Ninja, Dusk and the Ending with it.
