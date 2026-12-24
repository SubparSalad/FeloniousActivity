# Keeping the text translatable

The demo ships in English. This page is about not closing the door: a few habits that cost nothing now, so that translating later means paying a translator and not rebuilding the game. It checks the plan against the dialogue tables as they are today, and lists what each build week has to get right.

**Why bother in a prototype?** About 39% of Steam players had their client set to English in October 2026. Simplified Chinese had 22%, Russian 10% and Spanish 5% ([iXBT, from Valve's survey](https://ixbt.games/en/news/2026/11/02/valve-nazvala-samye-populiarnye-videokarty-steam-v-oktiabre-2026-goda-i-podtverdila-vaznost-russkoi-lokalizacii.html)). **No translation work belongs to version one.** Only the habits do.

## The short version

- **The tables are ready.** Every piece of text a player can read sits in a column Unreal can translate. `python3 Tools/check-text.py` now checks that on every push, because the mistake is invisible in English.
- **One plan had to change.** The phone log was going to keep finished English sentences on the server. That would fix one language into every save, and into every guest's phone in co-op. It has to keep *which line* and *which values*, and let each player's PC write the sentence. The build weeks and the multiplayer plan now say so.
- **Row names are forever.** `Lenny_Order_01` is how Unreal will match a line to its translation. Never rename or reuse one.
- **Two real bugs in the English turned up on the way.** Lenny's and Nadia's order texts would start with a small letter ("Good evening. a quarter of the Kevin please"), and Plumber could say "1 days". The second is fixed. The first needs one rule in the helper that fills in the words, now in week 13.
- **Two stand-in languages have been through every screen:** made-up text that's as long as a translation gets, and a German [machine draft](#the-german-machine-draft) of the first in-game day. The made-up text found 50 places on the screens where something ran out of its box, off the screen or over something else, all at the largest text size. The German found 17 of them. None is left. [What was found](#the-stretched-text-test) is below, and one command runs it again.
- **Translating the whole demo would cost roughly $2,300 to $4,500 a language** at 2026 rates. Translate the store page first.

## How it works in Unreal, in plain words

Unreal has two kinds of text. **String** is letters for the computer. **Text** (`FText` in C++, the pink pin in Blueprints) is a sentence for a person: it carries the words plus a **key**, a hidden name tag. For each language Unreal keeps a list from key to words. Change the language and every Text looks up its key and shows the other words, even while the game runs.

It goes wrong in three ways, and all three look perfect in English:

1. A line is stored as a String, so it has no key.
2. A sentence is glued together from pieces (**Append** `"You count it: "` + `$161` + `"."`), so there is no whole sentence to translate, and word order can't change.
3. The key changes when the table is imported again, so the translation no longer finds its line.

## What was checked

| Question | Answer |
| --- | --- |
| Is any player text stored as a String? | No. Of the 79 row types, only notes, voice directions, color codes, phone numbers and names for the code are Strings. Tables with no row type yet have a list in `Tools/check-text.py` of the columns a player will read, and a new column with words in it has to go on one list or the other |
| Does any line hold a character that breaks Unreal's fill-in step? | No backticks, no stray `{` or `}`, and no `|` after a `{Token}` |
| Do our `{Tokens}` match Unreal's own format? | Yes, exactly. **Format Text** uses the same braces. A misspelled token, or a plural that is never closed, is found on every push |
| Is any sentence built in C++ code? | No. The plugin sends names of lines, never words. One thing did slip past: when a save had a problem, the C++ handed the screen a finished English sentence. It now gives the name of a row, such as `Save_Damaged` |
| Do the guides glue any words together? | Not any more. A bag's size and weight, `5 / 24` and `+$101` were put together in the widget, so French couldn't move the sign. Each is a small line of its own in `DT_ScreenText` now |
| Can the fonts draw every letter? | Yes, and [most other alphabets too](#letters-the-fonts-dont-have) |
| Does any picture have words in it? | None yet. Keep signs, notes and labels as text on a model, not paint in a texture |
| Can a widget hold text? | Yes, for button labels. Unreal collects those too. A sentence still belongs in a table |

**How much there is to translate**, on 22 December 2026 and growing (`python3 Tools/check-text.py --count` prints it fresh):

| What | Words |
| --- | --- |
| Dialogue, all six demo versions | 26,600 |
| of which version one | 1,300 |
| Everything a version one player can read, with menus, gear and settings | 2,500 |
| The demo's texts and voicemails between the scenes | 2,200 |
| The whole demo | 32,500 |
| Also in the tables but not in the demo (the radio, the town, rivals, fronts, invented products, the case, what follows an arrest and what the crew says) | 40,500 |

The labels typed straight into widgets, such as `Accept`, come on top: about 85 of them in version one. Unreal gathers those from the widgets itself.

## The phone log keeps the line, not the sentence

The plan was for the server to fill in `{Amount}` and `{Time}`, then keep the finished text in the phone's history. It works until the second language: a save made in English shows English forever, and a French guest in your crew reads your language.

Keep this for each text instead:

| Kept | Example | Not |
| --- | --- | --- |
| Which table and row | `DT_Barks`, `Lenny_Order_01` | "Good evening. A quarter of the Kevin please..." |
| When, and whose thread | minute 6,882, `Lenny` | |
| The raw values it needs | Amount: row `Quarter`. Time: minute 6,900. ProductName: Kevin | "a quarter", "8 p.m." |

Each player's PC then turns that into a sentence when it draws the bubble. It's also smaller to send. The one catch: a row that's deleted leaves a hole in old saves, which is one more reason not to delete rows. If a row is missing, skip the bubble and keep its order's card.

This is for [issue 23](https://github.com/SubparSalad/feloniousactivity/issues/23). The log and its place in the save are written and tested (`Phone/PhoneLog.h` in the plugin); week 14 builds the phone on them.

## Filling in the words

One shared helper does it, using Unreal's **Format Text**. Never **Replace** on a String. Each kind of value has one way to be written, so French can write 160 $US and Germany can use a 24-hour clock without anyone touching a line:

| Token | Raw value | Turned into words with |
| --- | --- | --- |
| `{Rent}`, `{OfferPrice}` and all money | whole cents | One helper around `FText::AsCurrency` with USD. It shows **no cents for whole dollars** (`$160`) and two places for the rest (`$29.75`, `$0.25`). Blueprint's own **As Currency** can't: it always writes `$160.00` |
| `{Time}`, `{WindowStart}` | the game's minute | **As Time** with the short style, and the **invariant** time zone. Otherwise Unreal shifts it to the player's own zone |
| `{RentDay}`, `{InspectionDay}` | the day number | The seven `Day_` rows of [`DT_ScreenText`](../ui/screen-text.md) |
| `{Amount}`, `{BagWeight}` | a row of `DT_PackageSizes` | Its `DisplayName` |
| `{Weight}`, `{MemoryWeight}`, `{CameBack}` | grams | **As Number** with at most one decimal place (two on the jeweler's scale), put into the row `Weight_Grams` (`{Number} g`) |
| `{DaysSurvived}`, `{VisitorsToday}`, `{MemoryMinutes}` and every other count | a whole number | **As Number**, passed as a number so plurals work. Russian and Polish have three forms, so the number itself has to reach the line, never the finished word |
| A screen's size, such as 3440 × 1440 | two whole numbers | As plain digits. **As Number** would write 3,440 |
| `{ProductName}`, `{PlayerName}` | what the player typed | As it is |

`As Time` gives "8:00 PM" in English, like the phone's status bar, where the notes say "8 p.m.". Take what Unreal gives. The phone's big clock shows AM and PM too, so that there's one way to write a time.

**The capital letter rule.** Bag sizes are written "a quarter", so a line that starts with `{Amount}` needs a capital, but not from Kai, who never uses one. The rule: *when a filled-in value starts a sentence, give it a capital, unless some sentence in that line starts with a small letter, or the line's own words have no capitals at all.* The first half matters because Kai shouts now and then ("u left me on read. ME. {Amount} {Time}?"). Tried on all 218 lines where it matters, it's right every time: none for Kai's 50, capitals for everyone else. `Tools/check-text.py` tells you if a new line breaks the pattern.

**On a screen the rule is simpler:** a value that starts a `DT_ScreenText` row always gets a capital, because nobody there writes like Kai. "A quarter · 7 g", and in French "Dimanche · Jour 3", where a day's name is small in the middle of a sentence. What a player typed stays as they typed it.

**MGMT shouts.** Mr. Pruitt writes in capitals, but `{RentDay}` arrives as "Sunday". Show his texts and notes with the text block's **Transform Policy: To Upper**, so the filled-in words shout too.

## Rules for writing lines

These are habits for anyone adding to `Data/Story/`. The first one is a rule. The rest make a translator's day better.

1. **Never rename a row, and never reuse a row's name for a different line.** Add new rows at the end of their group. A line that's no longer used can stay.
2. **Whole sentences only.** A line never carries on from another line or from a button.
3. **A number and its word travel together.** English needs "1 day" but "3 days"; Russian and Polish have more forms than that. Unreal has a form for it: `{DaysSurvived}|plural(one=day,other=days)`. Easier still, write around it: "Rent is due Sunday" needs no plural.
4. **Don't lean on grammar around a token.** "{Amount} of the {ProductName}" is fine in English. In French or German the words around it depend on what it is. A translator can reorder the line, but can't know the product's gender.
5. **Say what's going on in the Note column.** Translators see lines in a list, not in the game. "Sarcastic. He is not a plumber" saves a wrong guess.
6. **Jokes and names can change.** The hot plate, the soup coupon and *Plumber's Choice* may need new jokes. That's fine: translate what it does, not what it says.
7. **A day's name can change inside a sentence.** "Every Sunday", "until Sunday" and "on Sunday" are three different words in Polish and Russian, and `{RentDay}` is only ever one of them. English can stay as it is. The translator writes around it ("Rent day: Sunday") or, because rent falls on a Sunday for the whole demo, types the right form into those 14 lines. `{InspectionDay}` does change, in two lines.
8. **Nobody has a gender the line doesn't need.** Already a rule, because players choose who Ash is. Many languages force a choice where English doesn't; Unreal's `|gender()` form, fed by the pronoun table, handles it.

**Room to grow.** Short English text can double or triple in translation ([W3C, using IBM's figures](https://www.w3.org/International/articles/article-text-size/index.en)):

| English length | Allow for |
| --- | --- |
| Up to 10 characters ("Accept") | 2 to 3 times as wide |
| 11 to 20 ("Hold your price") | About 2 times |
| 21 to 50 (a choice button) | 1.4 to 1.8 times |
| Over 70 (a caption) | 1.3 times |

So no text box gets a fixed width with no wrapping. The **Text size: Largest** setting (160%) tests half of it in English ([settings](../demo/settings-and-accessibility.md#text-size)). The other half is the next part.

## The stretched text test

Games are often tested in a language that doesn't exist: every sentence gets accents, a `[` and a `]`, and grows as much as a translation would. "Accept" becomes "[Åççéþťéöüå]". You can still read it, and three mistakes jump out:

- **Plain English** on the screen is in no table and can't be translated.
- **A missing `]`** means the end is cut off.
- **Two pairs of brackets in one sentence** show a sentence put together from pieces.

**How it was done.** The [demo screen guides](../guides/demo-screens/README.md) give every size and gap, so a script reads their tables, draws all 12 screens as a web page with the game's own fonts and words, and has a browser measure where each word ends up. That's 30 views, at the normal and the largest text, on a 1920 × 1080 screen and at a Steam Deck's shape.

**What broke: 50 things, all at the largest text size.** In English everything fitted.

| Screen | What went wrong | What the guide says now |
| --- | --- | --- |
| The room's prompt | The key, its word and the reason ran off the right edge | The reason has a line of its own, and all three lines wrap |
| Settings | The tab keys ran under the settings | They wrap |
| The pause menu | On a Steam Deck, the menu lay on top of the controls | The words wrap, and both cards sit higher |
| The phone and your price | The day, the time of a text, a key's word and the small notes were wider than the phone | They wrap |
| The title screen | The line about a broken save slid under **Quit** | It's part of the menu, below the last button |
| The scale | A long order pushed one panel over the other | Each order wraps |
| Naming your product | In German, the rules touched the counter beside them | A gap between them |

It also turned up something that was wrong in every language: the pause menu said "Your run is saved as you play" right above a warning that it isn't. Now one replaces the other.

**Run it again** after changing a guide, a size or a line on a screen. Ask Claude to do it, because it needs a browser that scripts can steer, and that isn't on your PC:

```
python3 Tools/draw-screens.py                        stretched
python3 Tools/draw-screens.py german                 the machine draft
python3 Tools/draw-screens.py --pictures /tmp/shots  with a picture of every screen
```

The rest runs on every push: `Tools/check-text.py` looks at each piece of text in the tables, and the tests in `Tools/tests/` check that nothing on a screen stays plain English.

A web page isn't Unreal, so the real test is [in week 23](#week-23-play-it-stretched). The browser test version of the game wasn't part of this: it's a try-out in English only, with words of its own typed into its pages.

### The German machine draft

[`docs/translation/german-machine-draft.csv`](german-machine-draft.csv) is the first in-game day in German: every menu, prompt, reason, hint and setting, Lenny and the welcome note, what Ash thinks, and the day's summary. That's 335 pieces and about 1,750 words.

> **A machine wrote it, and it is not for release.** Claude translated it in one go, and nobody who speaks German has read it. It's in the repository to test the screens with. A real translation starts from the English, with a person. Shipping this one would also have to be declared on Steam as AI-made.

**Why German:** four languages were measured with the game's own font on 46 of the shortest labels. French, Spanish and German all grow by about a quarter, and Brazilian Portuguese by 15%. But German has the widest single words by far, and a single word can't wrap. "Look speed" became *Umsehgeschwindigkeit*: 424 pixels at the largest text size, where the widest French word takes 233.

**What it showed.** Everything fits. Written out in full, the draft is 18% longer than the English, so the made-up text is the harder test of the two. It also met four choices that a translator needs an answer to:

- **"You" has two forms.** The game says *du* to the player. Lenny says *Sie*, because he's polite and has only just met Ash. Kai would say *du*. For each character, that belongs in the `Voice` column of `DT_Characters` before a real translation.
- **"The new guy. Or gal. Or whoever."** It works in German, but only because Lenny's joke is about not knowing. Any line that leans on an English word with no gender needs that same look.
- **Kevin has no gender either.** "A quarter of the Kevin" became "ein Viertel von Kevin", which sounds like the person. It's funny once. A translator may want the product's name in quotes.
- **Keys have names.** `LMB`, `Wheel` and `Hold E` are typed into the widgets and need translating as well. `W A S D` and `Q E` need something else: on a French keyboard those keys sit in other places, so the game has to ask Unreal which letter is printed there. That's for the version that lets you change the keys.

A changed English line doesn't have to be changed there too. The check only counts how many of its lines have become old.

### Letters the fonts don't have

`python3 Tools/fontkit.py "ąćę Привет"` says which of these letters each font is missing.

| Font | Has | Doesn't have |
| --- | --- | --- |
| **Inter**, nearly everything | All of Europe's Latin languages, Turkish, Vietnamese, Greek, Russian, Ukrainian | Chinese, Japanese, Korean, Arabic, Thai |
| **JetBrains Mono**, the landlord's typewriter | The same | The same, and the narrow space French puts before a `?` |
| **Caveat Brush**, what's written by hand | Western and Central Europe | Russian, Ukrainian, most of Vietnamese, small Greek letters, `₽`, `✓`, and the capital `ẞ` |

So the handwriting needs **Inter to fall back on** before a Russian or Greek version: in `Font_Handwritten`, **Add Sub-Font Family**, with Inter and the **Character Range** of those letters. Players write on that label too, when they name their product. So the [name box](../ui/README.md#5-name-your-product) takes A to Z and the accented letters up to `ž`, which the handwriting has, and nothing else until then.

## What each build week has to get right

### Week 13: the story's row types and the line picker

Two things go into Claude's prompt, and now do:

- **Fixed keys.** Unreal makes a key from the table's name, the row's name and the column. That has worked for years, but people still report keys changing when a CSV is imported again ([forum, November 2025](https://forums.unrealengine.com/t/datatable-localization-doesnt-work/425732)), and one report about automated imports was closed without a fix. So the row types set their own keys, in about ten lines shared by every table:

  ```cpp
  // In each row struct that players read. Not compiled yet: check it in week 13.
  virtual void OnPostDataImport(const UDataTable* Table, const FName RowName, TArray<FString>& Problems) override
  {
  #if WITH_EDITOR
      Line = FText::ChangeKey(Table->GetName(), RowName.ToString() + TEXT("_Line"), Line);
  #endif
  }
  ```

- **The fill-in helper uses Format Text**, with the capital letter rule.

### Week 14: the phone log

It keeps rows and values, as [above](#the-phone-log-keeps-the-line-not-the-sentence). Test it like this: after a text has arrived, change that line in the CSV and reimport. The old bubble should show the new words. If it still shows the old ones, the log is keeping sentences.

### Week 14: a ten-minute check that everything has a key

Unreal has a test language called `keys` that shows each text's key instead of its words. Anything still in English can't be translated ([Epic's page](https://dev.epicgames.com/documentation/unreal-engine/debugging-localization-keys-in-unreal-engine)).

1. Next to Play, open **⋮** and choose **Standalone Game**. In the editor's own window the test would change the editor's language too.
2. Press **`** to open the console, type `-culture=keys` and press Enter.
3. Pick up the phone and look around. Every bubble, prompt and button should turn into a jumble of names.
4. Write down anything still in English, and ask Claude to fix it. A product name you typed should stay as it is.

Do it again in week 23, when the menus exist, and before each demo version goes to testers.

### Week 23: play it stretched

> Not tried in Unreal yet. The names of the buttons come from Epic's [Localization Dashboard page](https://dev.epicgames.com/documentation/en-us/unreal-engine/localization-tools-in-unreal-engine) and two walkthroughs ([Georgy](https://docs.georgy.dev/ai-localization-automator/localization-setup), [Chris McCole](https://www.chrismccole.com/blog/localization-in-unreal-engine-ue4), written for older versions). If one is called something else, tell Claude.

The made-up text can go into the real game, dressed up as German. **Time:** half an hour, and nothing of it stays.

1. **Commit what you have first**, in VS Code's **Source Control**, so that cleaning up afterwards can't throw away anything real.
2. Open the project with `bash Tools/open-editor.sh`. At the top, **Tools** → **Localization Dashboard**.
3. On the left, click the target **Game**. Tick **Gather from Packages** and open it with its small arrow. Next to **Include Path Wildcards**, click **+** and type `Content/*` in the new line. Leave **Gather from Text Files** off: every word a player reads is in a table or a widget, and Unreal calls both packages.
4. Under **Cultures**, the native one should be **English**. Click **Add New Culture** and pick **German (de)**.
5. In the toolbar of that part, click **Gather Text**. When it's done, the English row shows how many words it found. Write that number down. It should be more than the line *words in demo version one* that `python3 Tools/check-text.py --count` prints near its end, and most likely ten times as many: Unreal takes whole tables, with the lines of later versions in them. If it's less, or 0, stop and tell Claude.
   - **If Gather shows a red cross:** people with the ready-built engine, which is the kind we use, report this since version 5.6, because a file called `Engine.manifest` is missing from it ([Epic's forum](https://forums.unrealengine.com/t/cannot-gather-text-using-ue-5-6/2546421)). In the target's settings, find **Target Dependencies**, untick everything under it, and click **Gather Text** again. That worked for two people there, on 5.6 and 5.7.1. Nobody mentions 5.9 or Linux, so if it doesn't help, give Claude the red lines from the log.
6. In the row for **German**, click **Export Text** and save the file as `German.po` in your home folder.
7. In a terminal, in the project's folder:

   ```
   python3 Tools/stretch-text.py ~/German.po
   ```

   It says how many translations it filled in. A translation is a whole line, not a word, so expect about one for every ten words you wrote down in step 5. Zero, or fewer than one for every thirty, means something is wrong: stop and tell Claude.
8. Back in the German row, click **Import Text** and pick `German.po`. Then click **Compile Text**.
9. Next to Play, **⋮** → **Standalone Game**. Press **`**, type `-culture=de`, press **Enter**.
10. Go through every screen, once with **Text size: Normal** and once with **Largest**. Write down what is plain English, has lost its last `]`, or lies on top of something else. These four are right as they are, so leave them off your list:
    - times such as `20:00`, because Germany has a 24-hour clock
    - money such as `160 $`, with the sign behind it
    - weights such as `7 g`, and other lone numbers and signs
    - a name you typed yourself, and the names of people
11. **Clean up.** Close the editor. In the terminal, `rm ~/German.po`. In **Source Control**, point at **Changes** and click the curved arrow, **Discard All Changes**. VS Code asks whether to delete the new files too: yes. Nothing from this test gets committed.

If a new line can't be found by the test because Unreal never gathered it, `keys` from week 14 shows it too.

## Later: actually translating

Not before version 6. The order that wastes least:

1. **The Steam page first.** A few hundred words, and wishlists by country show which languages are worth more. Steam lists the store page's languages and the game's languages separately, so the page can go first. Say plainly on it that the game is in English.
2. **Freeze the script.** Every line changed after this is paid for twice. Trim it first, too: version three's dialogue alone is more than half of the words, and nobody hears every line.
3. **In Unreal:** **Tools → Localization Dashboard**. Under the **Game** target, tick to gather from text files and from packages, add a language, then **Gather Text**. **Export Text** gives a `.po` file, the format every translator works with. **Import Text** brings it back, and **Compile Text** makes it playable.
4. **Send notes with it:** the Note column, the cast's voices from `DT_Characters`, and the [content rules](../content-rules.md), which hold in every language. Get the store and legal text read by a second person.
5. **Fonts.** Inter covers languages written in Latin, Greek and Cyrillic letters. Chinese, Japanese and Korean need a second font, added in the font asset with **Add Sub-Font Family** and a **Character Range**. Noto Sans CJK has the same free license as Inter, but the files are large. One **WBP_Text** widget means one place to change.
6. **Check in the game**, in **Standalone Game** with `-culture=fr`. Epic warns that the editor's own preview misses things.
7. **Packaging:** tick the languages under **Project Settings → Packaging → Localizations to Package**, and pick the matching **Internationalization Support** (Chinese isn't in the smallest one).

**Which languages.** Simplified Chinese and Russian are the biggest after English on Steam. German, French, Spanish and Brazilian Portuguese are the usual next four. The wishlists decide. One caution: this is a game about growing and selling drugs, and some countries' stores or laws may keep it out whatever language it speaks. Check before paying: [age ratings and store rules](../research/age-ratings-and-stores.md#country-by-country) recommends no Russian or Korean at launch.

**What it costs.** Average 2026 rates per word from English are about $0.07 for Russian, $0.08 for Spanish and Brazilian Portuguese, $0.10 for French and Simplified Chinese, $0.11 for German and $0.14 for Japanese ([Alconost, 3,200 projects](https://alconost.com/en/blog/localization-cost)). For the demo's 32,500 words that's about $2,300 for Russian, $3,200 for Chinese and $4,500 for Japanese, before checking it in the game. Dialogue with jokes can cost more than average.

**Machine translation** is tempting for lines like these, and players notice: the humor is the first thing to go. If it's ever used, Steam's AI disclosure on the store page has to say so.

## What hasn't been tested

There's no Unreal where this was written. In week 13 or 14, check that the ten lines of key code compile on 5.9, that `keys` works on Linux, and that `Transform Policy` also raises words that were filled in. In week 23, check that [the stretched file](#week-23-play-it-stretched) goes in and out of the Localization Dashboard. One thing to look at then, from memory: text that wraps by itself inside a box that fits its content can stay as narrow as the words before it. The guides give such text a fixed **Wrap At** for that reason.

## Sources

Checked 21 and 22 December 2026.

- **Epic:** [text localization](https://dev.epicgames.com/documentation/en-us/unreal-engine/text-localization-in-unreal-engine), [localization tools](https://dev.epicgames.com/documentation/en-us/unreal-engine/localization-tools-in-unreal-engine), [string tables](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-string-tables-for-text-in-unreal-engine), [changing language while running](https://dev.epicgames.com/documentation/unreal-engine/managing-the-active-culture-at-runtime), [the `keys` test language](https://dev.epicgames.com/documentation/unreal-engine/debugging-localization-keys-in-unreal-engine), [FText::AsCurrency](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/FText/AsCurrency) and [its number options](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/FNumberFormattingOptions), [how text wraps](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Slate/ETextWrappingPolicy), [fonts](https://dev.epicgames.com/documentation/en-us/unreal-engine/font-asset-and-editor-in-unreal-engine), [OnPostDataImport](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FTableRowBase/OnPostDataImport).
- **Others:** [W3C on text size in translation](https://www.w3.org/International/articles/article-text-size/index.en), [Alconost on prices](https://alconost.com/en/blog/localization-cost) and [on languages for indie games](https://alconost.com/en/blog/steam-language-mix-indies).
- **Counted here:** words and pieces of text by `Tools/check-text.py`, letters by `Tools/fontkit.py` from the font files, and widths by `Tools/draw-screens.py` in Chromium.
