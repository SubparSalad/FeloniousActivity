# Changing a number in the game

Prices, rent, how thirsty the plant is, when Lenny texts: every number you can tune is in a table in the `Data/` folder. This guide changes one from start to finish, and shows how to read the check that tells you when something is typed wrong. It takes about ten minutes the first time and one minute after that.

What each table holds is in [Game data](../../Data/README.md).

## 1. Open the table

1. Open **Visual Studio Code**: press the **Super** key (the one with the Windows logo), type `code`, and press **Enter**.
2. If the game isn't open yet: click **File** at the top left, then **Open Folder...**. In your home folder open **Dev**, click the **FeloniousActivity** folder once, and click **Open**.
3. The list of files is on the left. If you don't see it, press **Ctrl+Shift+E**.
4. Click **Data**, then **Economy**, then **DT_PackageSizes.csv**. The table opens as text.

The first line holds the column names. Every line after it is one row, and commas separate the cells, in the same order as the column names:

```
Name,Version,DisplayName,Grams,StreetPriceUSD,Notes
Eighth,1,an eighth,3.5,35,"An eighth of an ounce. The most common small bag."
```

So the row `Eighth` has `3.5` under `Grams` and `35` under `StreetPriceUSD`.

## 2. Change the number

1. Click right behind the `35` in the row `Eighth`.
2. Press **Backspace** twice and type `40`.
3. Press **Ctrl+S** to save. The dot on the file's tab turns back into an ✕ when it's saved.

Type numbers plain: `40`, never `$40`. A decimal uses a dot, `3.5`, because a comma starts the next cell.

## 3. Run the check

1. In VS Code, click **Terminal** at the top, then **New Terminal**. A panel opens at the bottom.
2. Click in it, type this, and press **Enter**:

   ```
   python3 Tools/check-data.py
   ```

When everything is fine, it prints this:

```
  ✓ Data tables: 133 CSV files read, and every cell fits its column, its links and the design rules.
```

The number of files grows with the game. The ✓ is what counts: go on to step 5. If there's also a line with a **-**, it's a note about work that comes later, not a mistake, and there's nothing for you to do about it.

## 4. If it finds a mistake

Say you typed `$40`. The check prints this:

```
  ✗ Data/Economy/DT_PackageSizes.csv:3:24
      Row Eighth, column StreetPriceUSD: "$40" has to be a plain number, with no $, %, units or spaces. Put 40.
```

- **The first line is the place:** the file, then the line, then how many letters into that line. Hold **Ctrl** and click it, and VS Code jumps to that cell.
- **The second line is the mistake:** the row, the column, what's wrong, and what to put instead.

Fix it, press **Ctrl+S**, click in the terminal, press the **Up arrow** to get the command back, and press **Enter**.

Start with the first problem when there are several. A missing quote or comma can confuse the lines after it, and they often go away together.

| It says | What happened | Do this |
| --- | --- | --- |
| *has one cell too many* | There's a comma where there shouldn't be one, often `160,50` for `160.50` or `1,700` for `1700` | Type what it says to put. A decimal uses a dot, thousands have nothing between them, and text with a comma in it needs a double quote at each end: `"Fabric pot, 11 L"` |
| *has one cell too few* | A comma got deleted | Put it back between the two cells the message names |
| *a double quote opens here and never closes* | The `"` at the end of a text is gone | Put it back at the end of that text |
| *there is no row "Eigth" in DT_PackageSizes* | This cell names a row in another table, and the name is misspelled in one of the two | Look at the row's name in the other table. If it's right there, copy it into this cell. If that's the one with the typo, fix it there. Capitals count |
| *was called Eighth at the last commit* or *Row Eighth is gone* | You changed or deleted a row's name, the first cell of the line, and something still looks for the old one | Put the old name back, or the whole line |
| *this line holds two rows* | The line break between two rows got deleted | Click in front of the second row's name and press **Enter** |
| *Git left two versions of the same lines here* | The table changed in two places at once, and Git couldn't pick | Ask Claude to sort it out |
| *only arrives in demo version 4, and this row is in version 1* | The name is right, but version one doesn't have that thing yet | Pick one of the names it lists |
| *has to be below GradeExoticMin (90)* | Each number is fine, but the two together make no sense | Change one of the two |
| *has to be True or False* in many rows | A spreadsheet saved `True` as `TRUE` | Press **Ctrl+H**, replace `TRUE` with `True` and `FALSE` with `False`, with the **Aa** button on so capitals count |
| *a spreadsheet pushed text past the last column* | The spreadsheet opened the table with **Semicolon** ticked, and cut every cell that has a semicolon in two | Undo everything in that table, as it says under this list. Then make your change again, and open the table [this way](#with-a-spreadsheet) |
| *"StreetPriceUS" is not a column of this table* | The first line got changed | Put the name it gives you. Unreal only finds a column by its exact name |

**Big changes since the last commit.** The check also lists numbers that are now at least five times bigger or smaller than in your last commit, or went to or from 0, such as `was 35 and is now 350`. That's a question, not a mistake: if you meant it, carry on. If you didn't, it's an extra zero.

**To undo everything you changed in a table:** click the branch icon in the bar on the far left (**Source Control**), right-click the file under **Changes**, click **Discard Changes**, then **Discard File**. The table goes back to your last commit, and what you typed since then is gone for good ([more ways to undo](saving-your-work.md#undoing-mistakes)). If you only want to look, click the file instead: the old version is on the left and yours is on the right.

**If you're stuck,** ask Claude: "check-data.py finds a problem I don't understand, please look at it." It can run the check itself.

## 5. See it in the game

1. Open the project in Unreal: `bash Tools/open-editor.sh`.
2. Press **Ctrl+Space** to open the **Content Drawer**, and open the folder **FeloniousActivity**, then **Data**.
3. Right-click **DT_PackageSizes** and click **Reimport**.
4. Press **▶ Play** and look for the new price.

If nothing changed, see [When it doesn't work](build-weeks/when-it-doesnt-work.md#data-tables), the row *A change to the CSV does nothing*. From build week 1 on, a [test inside Unreal](tests-in-unreal.md) tells you which tables you forgot to reimport.

When you like the number, commit it: [Saving your work](saving-your-work.md).

## With a spreadsheet

**VS Code is the safest place to change a table.** A spreadsheet such as LibreOffice Calc writes the whole file again when it saves, and one wrong tick while it opens the file cuts cells in two. If you'd still rather see columns:

1. Open **LibreOffice Calc**: press the **Super** key, type `calc`, and press **Enter**. Click **File**, then **Open...**, and pick the table.
2. A window named **Text Import** comes up before the table does. Under **Separator Options**, leave **Detected (,)** picked. A LibreOffice older than 25.2 has no **Detected**: there, and whenever you pick **Separated by** yourself, tick **Comma** and untick **Tab** and **Semicolon**. Some texts in the tables have a semicolon in them, and Calc would cut those cells in two.
3. Further down in the same window, leave **Detect special numbers** without a tick. With it, Calc saves `True` as `TRUE` and turns a color such as `6E4431` into a huge number. Click **OK**.
4. Change your cells, then press **Ctrl+S**. Calc asks which file format to use: click **Use Text CSV Format**.
5. [Run the check](#3-run-the-check). Calc writes numbers its own way, `9` for `9.00` and `0.1` for `0.10`, and that changes nothing in the game.

## Good to know

- **Try a number before you change it.** In the [browser prototype](../../Tools/prototype/README.md#try-a-different-number), tap **Settings**, then **About**, then **For testers** at the bottom, then **Open the Sandbox**. It has a slider for the rent, your starting price, the first text, how fast plants grow and how long a day lasts. **Copy my numbers** there says which cell to change here.
- **Row names** (the first cell) are how the game and the other tables find a row. Leave them alone when you tune numbers.
- **VS Code is the safest place to edit.** A spreadsheet such as LibreOffice rewrites the whole file when it saves. If you use one, open and save the table [this way](#with-a-spreadsheet), and run the check afterwards.
- **Change the CSV, not the table in Unreal.** The next reimport overwrites what you typed in Unreal.
- **One number at a time** when you tune, so you know which one made the difference.
