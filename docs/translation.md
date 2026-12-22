# Keeping the text translatable

The demo ships in English. This page is about not closing the door: a few habits that cost nothing now, so that translating later means paying a translator and not rebuilding the game. It checks the plan against the dialogue tables as they are today, and lists what each build week has to get right.

**Why bother in a prototype?** About 39% of Steam players had their client set to English in October 2026. Simplified Chinese had 22%, Russian 10% and Spanish 5% ([iXBT, from Valve's survey](https://ixbt.games/en/news/2026/11/02/valve-nazvala-samye-populiarnye-videokarty-steam-v-oktiabre-2026-goda-i-podtverdila-vaznost-russkoi-lokalizacii.html)). **No translation work belongs to version one.** Only the habits do.

## The short version

- **The tables are ready.** Every piece of text a player can read sits in a column Unreal can translate. `python3 Tools/check-text.py` now checks that on every push, because the mistake is invisible in English.
- **One plan had to change.** The phone log was going to keep finished English sentences on the server. That would fix one language into every save, and into every guest's phone in co-op. It has to keep *which line* and *which values*, and let each player's PC write the sentence. The build weeks and the multiplayer plan now say so.
- **Row names are forever.** `Lenny_Order_01` is how Unreal will match a line to its translation. Never rename or reuse one.
- **Two real bugs in the English turned up on the way.** Lenny's and Nadia's order texts would start with a small letter ("Good evening. a quarter of the Kevin please"), and Plumber could say "1 days". The second is fixed. The first needs one rule in the helper that fills in the words, now in week 13.
- **Translating the whole demo would cost roughly $1,200 to $2,300 a language** at 2026 rates. Translate the store page first.

## How it works in Unreal, in plain words

Unreal has two kinds of text. **String** is letters for the computer. **Text** (`FText` in C++, the pink pin in Blueprints) is a sentence for a person: it carries the words plus a **key**, a hidden name tag. For each language Unreal keeps a list from key to words. Change the language and every Text looks up its key and shows the other words, even while the game runs.

It goes wrong in three ways, and all three look perfect in English:

1. A line is stored as a String, so it has no key.
2. A sentence is glued together from pieces (**Append** `"You count it: "` + `$161` + `"."`), so there is no whole sentence to translate, and word order can't change.
3. The key changes when the table is imported again, so the translation no longer finds its line.

## What was checked

| Question | Answer |
| --- | --- |
| Is any player text stored as a String? | No. Of the 60 row types, only notes, voice directions, color codes, phone numbers and names for the code are Strings |
| Does any line hold a character that breaks Unreal's fill-in step? | No backticks, and no `|` after a `{Token}` |
| Do our `{Tokens}` match Unreal's own format? | Yes, exactly. **Format Text** uses the same braces |
| Is any sentence built in C++ code? | No. The plugin sends names of lines, never words |
| Does any picture have words in it? | None yet. Keep signs, notes and labels as text on a model, not paint in a texture |
| Can a widget hold text? | Yes, for button labels. Unreal collects those too. A sentence still belongs in a table |

**How much there is to translate**, on 21 December 2026 and growing (`python3 Tools/check-text.py --count` prints it fresh):

| What | Words |
| --- | --- |
| Dialogue, all six demo versions | 15,300 |
| of which version one | 1,100 |
| Everything a version one player can read, with menus, gear and settings | 1,600 |
| The whole demo | 16,500 |
| Also in the tables but not in the demo (skills, contacts, the town, rivals, the case and what follows an arrest) | 6,400 |

## The phone log keeps the line, not the sentence

The plan was for the server to fill in `{Amount}` and `{Time}`, then keep the finished text in the phone's history. It works until the second language: a save made in English shows English forever, and a French guest in your crew reads your language.

Keep this for each text instead:

| Kept | Example | Not |
| --- | --- | --- |
| Which table and row | `DT_Barks`, `Lenny_Order_01` | "Good evening. A quarter of the Kevin please..." |
| When, and whose thread | minute 6,882, `Lenny` | |
| The raw values it needs | Amount: row `Quarter`. Time: minute 6,900. ProductName: Kevin | "a quarter", "8 p.m." |

Each player's PC then turns that into a sentence when it draws the bubble. It's also smaller to send. The one catch: a row that's deleted leaves a hole in old saves, which is one more reason not to delete rows. If a row is missing, skip the bubble.

This is for [issue 23](https://github.com/SubparSalad/feloniousactivity/issues/23), built in week 14.

## Filling in the words

One shared helper does it, using Unreal's **Format Text**. Never **Replace** on a String. Each kind of value has one way to be written, so French can write 160 $US and Germany can use a 24-hour clock without anyone touching a line:

| Token | Raw value | Turned into words with |
| --- | --- | --- |
| `{Rent}`, `{OfferPrice}` and all money | whole cents | **As Currency** (`FText::AsCurrencyBase`, USD) |
| `{Time}`, `{WindowStart}` | the game's minute | **As Time** with the short style, and the **invariant** time zone. Otherwise Unreal shifts it to the player's own zone |
| `{RentDay}`, `{InspectionDay}` | the day number | The seven `Day_` rows of [`DT_ScreenText`](ui/screen-text.md) |
| `{Amount}`, `{BagWeight}` | a row of `DT_PackageSizes` | Its `DisplayName` |
| `{Weight}`, `{MemoryWeight}` | grams | **As Number** with one decimal place, put into a tiny line of its own, `{Number} g` |
| `{DaysSurvived}`, `{VisitorsToday}`, `{MemoryMinutes}` | a whole number | **As Number**, passed as a number so plurals work |
| `{ProductName}`, `{PlayerName}` | what the player typed | As it is |

`As Time` gives "8:00 PM" in English, like the phone's status bar, where the notes say "8 p.m.". Take what Unreal gives.

**The capital letter rule.** Bag sizes are written "a quarter", so a line that starts with `{Amount}` needs a capital, but not from Kai, who never uses one. The rule: *when a filled-in value starts a sentence, give it a capital, unless some sentence in that line starts with a small letter, or the line's own words have no capitals at all.* The first half matters because Kai shouts now and then ("u left me on read. ME. {Amount} {Time}?"). Tried on all 218 lines where it matters, it's right every time: none for Kai's 50, capitals for everyone else. `Tools/check-text.py` tells you if a new line breaks the pattern.

**MGMT shouts.** Mr. Pruitt writes in capitals, but `{RentDay}` arrives as "Sunday". Show his texts and notes with the text block's **Transform Policy: To Upper**, so the filled-in words shout too.

## Rules for writing lines

These are habits for anyone adding to `Data/Story/`. The first one is a rule. The rest make a translator's day better.

1. **Never rename a row, and never reuse a row's name for a different line.** Add new rows at the end of their group. A line that's no longer used can stay.
2. **Whole sentences only.** A line never carries on from another line or from a button.
3. **A number and its word travel together.** English needs "1 day" but "3 days"; Russian and Polish have more forms than that. Unreal has a form for it: `{DaysSurvived}|plural(one=day,other=days)`. Easier still, write around it: "Rent is due Sunday" needs no plural.
4. **Don't lean on grammar around a token.** "{Amount} of the {ProductName}" is fine in English. In French or German the words around it depend on what it is. A translator can reorder the line, but can't know the product's gender.
5. **Say what's going on in the Note column.** Translators see lines in a list, not in the game. "Sarcastic. He is not a plumber" saves a wrong guess.
6. **Jokes and names can change.** The hot plate, the soup coupon and *Plumber's Choice* may need new jokes. That's fine: translate what it does, not what it says.
7. **Nobody has a gender the line doesn't need.** Already a rule, because players choose who Ash is. Many languages force a choice where English doesn't; Unreal's `|gender()` form, fed by the pronoun table, handles it.

**Room to grow.** Short English text can double or triple in translation ([W3C, using IBM's figures](https://www.w3.org/International/articles/article-text-size/index.en)):

| English length | Allow for |
| --- | --- |
| Up to 10 characters ("Accept") | 2 to 3 times as wide |
| 11 to 20 ("Hold your price") | About 2 times |
| 21 to 50 (a choice button) | 1.4 to 1.8 times |
| Over 70 (a caption) | 1.3 times |

So no text box gets a fixed width with no wrapping. The **Text size: Largest** setting (160%) tests nearly the same thing today, in English ([settings](settings-and-accessibility.md#text-size)).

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

## Later: actually translating

Not before version 6. The order that wastes least:

1. **The Steam page first.** A few hundred words, and wishlists by country show which languages are worth more. Steam lists the store page's languages and the game's languages separately, so the page can go first. Say plainly on it that the game is in English.
2. **Freeze the script.** Every line changed after this is paid for twice. Trim it first, too: version three's dialogue alone is more than half of the words, and nobody hears every line.
3. **In Unreal:** **Tools → Localization Dashboard**. Under the **Game** target, tick to gather from text files and from packages, add a language, then **Gather Text**. **Export** gives a `.po` file, the format every translator works with. **Import** brings it back, and **Compile** makes it playable.
4. **Send notes with it:** the Note column, the cast's voices from `DT_Characters`, and the [content rules](content-rules.md), which hold in every language. Get the store and legal text read by a second person.
5. **Fonts.** Inter covers languages written in Latin, Greek and Cyrillic letters. Chinese, Japanese and Korean need a second font, added in the font asset with **Add Sub-Font Family** and a **Character Range**. Noto Sans CJK has the same free license as Inter, but the files are large. One **WBP_Text** widget means one place to change.
6. **Check in the game**, in **Standalone Game** with `-culture=fr`. Epic warns that the editor's own preview misses things.
7. **Packaging:** tick the languages under **Project Settings → Packaging → Localizations to Package**, and pick the matching **Internationalization Support** (Chinese isn't in the smallest one).

**Which languages.** Simplified Chinese and Russian are the biggest after English on Steam. German, French, Spanish and Brazilian Portuguese are the usual next four. The wishlists decide. One caution: this is a game about growing and selling drugs, and some countries' stores or laws may keep it out whatever language it speaks. Check before paying: [age ratings and store rules](research/age-ratings-and-stores.md#country-by-country) recommends no Russian or Korean at launch.

**What it costs.** Average 2026 rates per word from English are about $0.07 for Russian, $0.08 for Spanish and Brazilian Portuguese, $0.10 for French and Simplified Chinese, $0.11 for German and $0.14 for Japanese ([Alconost, 3,200 projects](https://alconost.com/en/blog/localization-cost)). For the demo's 16,500 words that's about $1,150 for Russian, $1,650 for Chinese and $2,310 for Japanese, before checking it in the game. Dialogue with jokes can cost more than average.

**Machine translation** is tempting for lines like these, and players notice: the humor is the first thing to go. If it's ever used, Steam's AI disclosure on the store page has to say so.

## What hasn't been tested

There's no Unreal where this was written. In week 13 or 14, check that the ten lines of key code compile on 5.9, that `keys` works on Linux, and that `Transform Policy` also raises words that were filled in.

## Sources

Checked 21 December 2026.

- **Epic:** [text localization](https://dev.epicgames.com/documentation/en-us/unreal-engine/text-localization-in-unreal-engine), [localization tools](https://dev.epicgames.com/documentation/en-us/unreal-engine/localization-tools-in-unreal-engine), [string tables](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-string-tables-for-text-in-unreal-engine), [changing language while running](https://dev.epicgames.com/documentation/unreal-engine/managing-the-active-culture-at-runtime), [the `keys` test language](https://dev.epicgames.com/documentation/unreal-engine/debugging-localization-keys-in-unreal-engine), [fonts](https://dev.epicgames.com/documentation/en-us/unreal-engine/font-asset-and-editor-in-unreal-engine), [OnPostDataImport](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FTableRowBase/OnPostDataImport).
- **Others:** [W3C on text size in translation](https://www.w3.org/International/articles/article-text-size/index.en), [Alconost on prices](https://alconost.com/en/blog/localization-cost) and [on languages for indie games](https://alconost.com/en/blog/steam-language-mix-indies).
- **Counted here:** words and pieces of text by `Tools/check-text.py`.
