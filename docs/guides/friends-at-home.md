# Play with a friend on your Wi-Fi

Your CachyOS PC runs the game, and a friend on a Windows PC joins it in their browser. Both PCs must be on the same home network. Nothing is put on the internet, and the friend installs nothing.

> **What has been tried.** Friends in one room has been checked between windows on one computer. It has not been tried on two real PCs, and neither have the firewall steps. If you see something different, tell Claude and fix this page together.

## Set up once

1. Press the **Meta** key (the Windows key), type `Konsole`, press **Enter**. A terminal opens.
2. Copy this line, click in the terminal, press **Ctrl+Shift+V**, then **Enter**. It installs Node, which runs the room, and Git:

   ```fish
   sudo pacman -S --needed nodejs git
   ```

   Type your password when it asks (nothing shows while you type), then **Enter**. If it asks to proceed, press **Enter** again.
3. Install Emscripten, which turns the game's code into something a browser can run. It is about 2 GB. Run these one at a time:

   ```fish
   git clone https://github.com/emscripten-core/emsdk ~/emsdk
   ~/emsdk/emsdk install 7.0.5 && ~/emsdk/emsdk activate 7.0.5
   ```

   If the first line says `emsdk` already exists, you have it from before. Get its newest list, then run the second line:

   ```fish
   git -C ~/emsdk pull
   ```

## Get the newest version

1. Open **VS Code** with the project's folder.
2. Press **Ctrl+Shift+G**. The **Source Control** panel opens on the left.
3. Look under **Changes**. If files are listed, [save that work first](saving-your-work.md#the-daily-loop).
4. Move the mouse over the **Changes** line, click the **⋯** at its right end, then **Pull**.

## Start the game

1. In the terminal, go to the project's folder and start it. If your folder is somewhere else, change the first line:

   ```fish
   cd ~/Dev/FeloniousActivity
   bash Tools/play-with-friends.sh
   ```

2. It builds the page, then starts the room. The build runs every time you start it and takes a few minutes. Wait for this line:

   ```text
   On this PC:      http://localhost:8787/friends.html
   ```

3. **Leave the terminal open.** Closing it stops the game for your friend.
4. Hold **Ctrl** and click the address, or type it into your browser's address bar. Use Firefox, Chrome or Edge.
5. If it asks your age, answer it. Press **New run**, or **Continue** if you want to carry on.

## Invite your friend

1. In the line near the top of the game, click **Copy invite link**. The button changes to **Copied**. If a box opens instead, press **Ctrl+C**, then **OK**.
2. Send the link to your friend in any chat or email. It has your PC's home network address in it, not `localhost`.

Your friend, on the Windows PC:

1. Connects to the same Wi-Fi as you.
2. Opens **Edge**, **Chrome** or **Firefox**.
3. Clicks the link, or copies it, clicks the address bar, presses **Ctrl+V** and then **Enter**.
4. Answers the age question if it asks.
5. Types a name under **What should they call you?** and clicks **Ask to come in**.

You, on your PC: the line near the top now says that your friend wants to come in. Click **Let in**.

Your friend, again: if a title screen shows, clicks **New run** or **Continue**. It joins your game.

Your friend has to ask only once. The room remembers them in that browser. Nobody else gets in with just the link, not even into an empty room.

When you stop playing, both of you close the game's tab, then you press **Ctrl+C**. Another day, start it again and press **Continue**. If you started it less than ten minutes after stopping, your run may open by itself.

The line near the top shows the room's code, which player you are, how many are here and who is hosting. Up to four can play.

## The buttons in that line

The buttons hide while the title screen or a menu is open. Close it to get them back.

| Button | What it does |
| --- | --- |
| **Copy invite link** | Copies the link for a friend |
| **Pause for everyone** | Stops the clock for all of you. It appears when somebody else is in the room |
| **Carry on** | Starts the clock again. Anybody can press it |
| **Players** | Opens the list: who is here, who hosts and how steady each connection is. Two ticks are under it. **I can host**: untick it if you would rather not. **Keep me as host**: only the host sees it, and the hosting then stays with you until you drop |
| **Make me host** | Asks to move the hosting to your window. You see it when somebody else hosts, and it happens once nothing is held and nobody is at the door |
| **Drop me for 10 s** | A test: cuts you off for ten seconds, so you can watch the other player take over |

The game moves the hosting by itself too. When the host drops, the steadiest of the others takes over. When somebody else's connection has been clearly better for a while, it moves to them at a calm moment. A phone, or a window you can't see, gives the hosting back after about a minute when somebody at a computer can take it.

## Names, and taking somebody out

1. Click **Players**.
2. To change your own name, click **Change name**, type it and click **Save**.
3. To take somebody out, click **Remove** next to their name, then **Really remove?**. Only the player who opened the room first sees this button. They have to ask again to come back.

## When there are two copies of your run

This happens when one of you played on without the other. A card shows both copies, each with its day, time and cash. Nothing changes until somebody picks.

1. Agree which one you want to go on with.
2. Click **Play this one** next to it, or **Keep this one** if it is the one you are playing now.
3. The button changes to **Really? The other is set aside.** Click it again.

Everybody then plays that copy. The other stays on its own computer, but there is no button yet that opens it again.

## Stop

1. Click the terminal that is running the game.
2. Press **Ctrl+C**.

## If it doesn't work

### Your friend is asked for a name again, or you are locked out of your own room

The room knows each of you by something kept in the browser. Another browser, a private window, or pressing **Delete everything** makes you a stranger. Let the friend in again. If you are the one outside and nobody is in to answer, stop the game, then make the room forget everybody:

```fish
mv ~/Dev/FeloniousActivity/Saved/Friends/rooms.json ~/Dev/FeloniousActivity/Saved/Friends/rooms-old.json
```

Start it again. The first to open the room owns it, so open it yourself before you send the link.

### Your friend's browser can't reach the page

**Check the firewall.** Open a second terminal and run:

```fish
sudo ufw status
```

If it says `Status: inactive`, or the command is not found, this is not the problem. If it says `Status: active`, let home network devices reach the game:

```fish
sudo ufw allow from 192.168.0.0/16 to any port 8787 proto tcp
```

Then your friend reloads the page. That line is for a link that starts with `http://192.168.`. If yours starts with `http://10.`, use `10.0.0.0/8` in its place. If it starts with `http://172.`, use `172.16.0.0/12`.

To remove the rule when you are done, run the same line with `delete` after `ufw`:

```fish
sudo ufw delete allow from 192.168.0.0/16 to any port 8787 proto tcp
```

**Check the Wi-Fi.** A **guest** Wi-Fi usually stops devices from seeing each other. Put both PCs on the main home Wi-Fi.

### The link worked before and doesn't now

Your router may have given your PC a new address. Check the game is still running in the terminal, press **Copy invite link** again and send the new link.

### Your friend sees "Your game is another version"

One of you has an old page. Both of you press **Ctrl+F5**. If it stays, stop the game with **Ctrl+C**, run `bash Tools/play-with-friends.sh` again, and both reload.

### It says it can't find Emscripten

Do step 3 of [Set up once](#set-up-once), then start the game again.

### Something else

Copy everything the terminal says and paste it to Claude, with what you clicked and what you saw.
