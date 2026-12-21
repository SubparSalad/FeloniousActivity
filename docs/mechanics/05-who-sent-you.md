# M5. Who sent you?

**In one line:** every new buyer is a bet. You can check who sent them, watch how they act and decide whether to sell, sell small or send them away, and both kinds of mistake cost you something.

| | |
| --- | --- |
| **Fits** | Version 2 (Mitch, the undercover buyer) and version 3 (plus-ones and referrals: Tobes and Wren) |
| **Builds on** | #34 undercover buys, #295 a plus-one, #21 word of mouth, the `ReferredBy`, `TalkRisk` and `bIsUndercover` columns in `DT_Customers`, the `NewFaceAtDoor` and `UndercoverSale` heat events, and 262 and 349 in the 500-idea list (a secret knock, a regular who vouches for you) |
| **New here** | Checking a referral, clues that point both ways, and a real cost for turning away an honest buyer |
| **Size** | 1 week for Mitch in version 2, another week to make it general in version 3 |

## How it plays

An unknown number texts: "hey kai said you could help me out. mitch". You can answer right away, or first text Kai: "you send a guy named mitch?"

Kai answers when Kai answers. Maybe in ten minutes: "mitch?? idk man i talk to a lot of people". Maybe not before Mitch's window. Asking costs you a little with Kai if you do it every time ("bro its fine"), and costs you nothing if you only do it for people you're unsure of.

Mitch knocks wrong; your regulars use the knock you taught them. He's early. Through the chain he asks how much you can do and where it comes from. None of that proves anything. Tobes, Kai's friend, also knocks wrong and asks too many questions, and Tobes is just nosy.

You choose: sell him the eighth he asked for, sell him a gram and see, or say you don't know what he's talking about and shut the door. Sell to Mitch and you've made an undercover sale, the biggest heat event in the demo. Turn Tobes away and Kai is annoyed, Tobes's money goes elsewhere, and the regulars hear you've gone paranoid.

## The rules

**Buyer types.** Every new face has a hidden type. Version 2 has two, Legit and Undercover; stage 3 adds Rival Scout and Thief.

**Clues.** Each type shows clues with different chances. Every clue appears for both types, and no clue proves anything on its own, so it's a judgment, not a checklist.

| Clue | Legit | Undercover |
| --- | --- | --- |
| Names a regular who sent them | 90% | 70% |
| That regular confirms when you ask | 85% | 10% |
| Doesn't know the regulars' knock | 60% | 95% |
| Arrives outside the window they were given | 20% | 40% |
| Asks for more than a first-timer usually buys | 15% | 60% |
| Asks where it comes from | 10% | 50% |

These are starting picks for tuning, in a data table.

**Checking a referral is the strongest single clue**, as the table shows, and it's under your control: you have to ask, and you have to wait. That also gives `TalkRisk` a second job. A regular who talks a lot is the easiest name for a stranger to borrow, so undercover buyers name the chattiest regulars most often: Lenny (`TalkRisk` 0.30), who tells people at the bus stop, more than Kai (0.15) or Nadia (0.10). Kai, meanwhile, sends you the most real referrals (`ReferralChancePerWeek` 0.25). The regulars who bring the most new faces are the ones whose names get borrowed, which is the kind of tension the game wants.

**Selling small** is the middle option. A single gram to an undercover buyer adds less heat than an eighth, and a legit buyer gets something, just less, and trusts you a bit less.

**Both mistakes cost something.**

| You... | They were legit | They were undercover |
| --- | --- | --- |
| Sell | A sale, a new customer | `UndercoverSale` heat (25 in `DT_HeatEvents`) and a strong lead for the law side |
| Sell small | A small sale, a bit less trust | Less heat, still a lead |
| Refuse | Lost sale, the referrer's trust drops, word of mouth says you're paranoid | Nothing happens. You never find out you were right, unless the recap tells you. |

**A gut feeling, if you want one.** A `Thought` line (a channel the story tables already have) can give a hint after the door closes ("Something about him...") whose accuracy grows with experience (#206). It never shows a number.

## How it connects

- **Heat:** `NewFaceAtDoor` and `UndercoverSale` already exist. This decides when they fire and how big.
- **The grapevine (M3):** every stranger at the door is also a visit Doreen counts.
- **Regulars keep a diary (M7):** refusing someone a regular sent becomes a memory for that regular.
- **Nerve (M9):** after a close call you see clues everywhere, and the gut feeling gets worse, not better.
- **Story:** Mitch ("a buyer with too many tells"), Tobes (left ambiguous on purpose) and Wren (Nadia's friend) are already written. This gives their scenes something to decide.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_BuyerClues` (new) | `LegitChance`, `UndercoverChance`, `RivalChance`, `Bark` | One row per clue, with the line that shows it |
| `DT_TrustEvents` | new rows `ReferralChecked`, `TurnedAwayMyFriend` | The referrer's reaction |
| `DT_Customers` | existing `ReferredBy`, `TalkRisk`, `bIsUndercover` | Already there |

## Build it small

- **Version 2.** Mitch is one scripted undercover with three clues, and Kai can confirm or deny him. One new heat outcome for selling small.
- **Version 3.** Turn the clue table on for every new face, so Tobes and Wren roll their clues the same way.
- **A tuning tool.** A plain C++ test sends 1,000 new buyers through the table under three rules (sell to everyone, check everyone, refuse everyone) and prints the money and heat each rule ends with. If one rule clearly wins, the numbers need changing, because a solved choice isn't a choice.

## Done when

- In version 2, a tester who texts Kai before opening the door finds out Kai doesn't know Mitch and can avoid the undercover sale. A tester who sells to Mitch gets the heat, and the caught ending's recap names that sale.
- In version 3, a tester who refuses every new face loses Tobes's and Wren's money and gets a complaint from Kai or Nadia.
- The tuning test shows no single rule winning on both money and heat.

## Risks

- **Paranoia is safest.** The tuning test is there to catch this, and refusals have to cost enough that players sell to strangers sometimes.
- **Clues read as real-world advice.** Keep clues about this game's own rules (who sent them, the knock you taught, the window you gave) plus a few generic TV-drama behaviors. Never present them as how to spot real police.

**Content rules:** the main check is the game's own referral chain, and the behavior clues stay at TV-drama and news level (rule 10). Every buyer is an adult (rule 5).
