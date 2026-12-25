# Economy Overhaul (Dusklight mod) v2.6.0

An economy overhaul for Twilight Princess on the Dusklight PC port. Vendors charge more
(real-world inflation by default), arrows come in Barnes-style packs sized to your quiver, the game's text shows the
real prices and capacities, Agitha's bug rewards can be tuned, and an optional Blue Potion Delay makes healing harder to come by
early on.

Wallets are bigger (500 / 1,000 / 2,000, the same as Dusklight's **Bigger Wallets** option) on
every preset except Vanilla: the early game, until your first wallet upgrade, is pricier, and the
rest of the game plays more or less like vanilla.

The default preset, **Average**, is tuned for Dusklight's **x4 damage** setting (Settings >
Game), which you set yourself: there, the Magic Armor's 75% defense brings hits back to vanilla
damage.

`economy_overhaul.dusk` runs on **Windows** (x64, ARM64), **Linux** (x86_64, ARM64),
**macOS** (Apple Silicon, Intel), **Android** (ARM64) and **iOS** (ARM64). Built against
Dusklight v2.0.2.

## Features at a glance

- **Price multiplier** from 100% to 500%, or real-world inflation (the default), for every vendor and paid service.
- **Prices in dialogue** follow the multiplier, so shop text matches what you're charged.
- **Capacities in text** (wallets, quivers, slingshot pellets) match what the game actually
  allows, including the Custom Capacities mod.
- **Bigger wallets** (500 / 1,000 / 2,000) on every preset but Vanilla, with no setting needed.
- **Arrow packs:** choose between the usual amount, about half a quiver and a full quiver.
- **Golden bugs:** catch them with the clawshot or boomerang, and caught bugs stay gone.
- **Agitha's rewards:** choose which Rupees she hands you for each bug and each completed pair,
  up to a new **Gold Rupee** worth 500.
- **Blue Potion Delay** (optional): the Blue Potion is sold out until City in the Sky is
  cleared, then Malo Mart writes to announce its return.

## Compatibility

- **Custom Capacities** (com.darkzant.custom_capacities): compatible. Wallet, quiver and
  slingshot text shows the capacities you set there, and arrow packs scale with your custom
  quiver (a 200-arrow quiver offers 10 / 100 / 200).
- **Dusklight's Bigger Wallets option:** no longer needed, since the mod raises the wallets itself.
  Turning it on changes nothing. Custom Capacities wallet sizes take priority over the mod's.

## Install

1. Copy `economy_overhaul.dusk` into your Dusklight mods folder:
   - Windows: `%APPDATA%\TwilitRealm\Dusklight\mods`
   - Linux: `~/.local/share/TwilitRealm/Dusklight/mods`

   (Or just drag the file onto the Dusklight window.)
2. Open the **Mods** menu, make sure **Economy Overhaul** is enabled, and click
   **Reload** if it was already running.

This mod was previously called **Shop & Vendor Rebalance**. If you have
`shop_vendor_rebalance.dusk` (or an older `vendor_prices.dusk`) in your mods folder, delete it:
it's the same mod, and your settings carry over.

## Settings (Mods menu > Economy Overhaul)

| Setting | Default | What it does |
|---|---|---|
| **Vendor price multiplier** | 200% | `200%` = x2, `150%` = x1.5, anything from 100% to 500%. Applies to the next purchase. Balanced for the mod's bigger wallets. |
| **Real-world inflation (2006 to 2026)** | On | Replaces the multiplier with real inflation for your disc's region: NTSC-U 167%, PAL 154%, NTSC-J 119%, Korea 158%. |
| **Pack choices for arrows** | On | Arrow pack choice described below. Bombs are sold as in vanilla. |
| **Show multiplied prices in dialogue** | On | Prices named in shop and NPC text show the multiplied amount. |
| **Catch bugs with the clawshot or boomerang** | On | A golden bug brought back by either is caught as it reaches you. |
| **Caught bugs stay gone** | On | Golden bugs already in your collection no longer appear in Hyrule. |
| **Rupees in chests** | Same | Smaller or Bigger moves chest Rupees one size along 1 / 5 / 10 / 20 / 50 / 100 / 200 / 500 (Gold). On Smaller, a green Rupee stays green. |
| **Agitha's rewards** | Purple (50) / Orange (100) | The Rupee she gives for a single bug / for completing a pair. See below. |
| **Blue Potion Delay** | On | "Enable if you want the blue potion to be less accessible throughout your playthrough. Intended for playthroughs with little to no heart drops." |

## Prices

- **Dialogue shops** (Malo Mart, Barnes, Coro, Chudley, Fyer's cannon and other "pay N rupees?"
  choices): you are charged the multiplied price, and the "not enough rupees" check uses it too.
- **Running-total shops** (Trill's stand, Sera's milk): the total you owe is multiplied.
- Prices are no longer capped at your wallet size, so a price can go above 1000.
- Selling to vendors and rupees you receive are not changed.

## Prices in dialogue

With **Show multiplied prices in dialogue** on, the prices written in the game's text follow the
multiplier: shelf descriptions ("Lantern Oil 20 Rupees" reads 40 Rupees at 200%), shopkeeper
lines, Fyer's cannon, and so on. The text is rewritten each time it's shown, so changing the
multiplier updates it right away.

- A number counts as a price when the game colors it orange or it's followed by "Rupee(s)".
- Not changed: amounts of 1,000 Rupees or more (Malo Mart's donation goals), prizes, rewards,
  compensation and other rupees you receive.
- English and Japanese text (Japanese prices keep their full-width digits, like ２４ルピー). In
  another game language the text keeps its vanilla numbers (you are still charged the multiplied
  price).
- The list of messages is in `src/price_messages.inc`, generated from the game's message files by
  `tools/price_messages.py`.

## Capacities in text

The wallet, quiver and slingshot messages name the vanilla capacities (wallets 300 / 600 /
1,000, quivers 30 / 60 / 100, 50 pellets). This mod rewrites those numbers to what the game
actually allows, so they follow Dusklight's **Bigger Wallets** option and the **Custom Capacities**
mod. It's automatic: change the setting and the text follows the next time
it's shown. English text only.

- Wallets: "You got the big/giant wallet" and the three gear menu descriptions.
- Quivers: "You got the Hero's Bow", "You got the big/giant quiver" and the three gear menu
  descriptions.
- Slingshot: "You got the slingshot" and its item description.
- Bomb bags have no capacity in their text, so there's nothing to change.

## Arrows: choose a pack

Selecting arrows in a shop now works like Barnes's bomb counter:

> 10 arrows: 45 Rupees
> 50 arrows: 225 Rupees
> 100 arrows: 450 Rupees
>
> How many would you like? **10 arrows** / **50 arrows** / **100 arrows**

- The three packs are the shop's usual amount, about half your quiver, and a full quiver, so they
  grow when you upgrade (the game's choice box holds three options). With a quiver of 30 / 60 /
  100 they are 10-20-30 / 10-30-60 / 10-50-100. A bigger quiver from another mod gets bigger
  packs (200 arrows: 10-100-200).
- Bombs, water bombs and bomblings are sold exactly as in vanilla, in every shop.
- Each pack costs the shop's vanilla price per arrow times the pack size, times the multiplier.
- A pack that doesn't fit gets the Barnes treatment: "That's more than you can carry. Will you buy
  it anyway?" then "Are you sure? Don't be mad when you're overcharged for stuff you can't
  carry!" Saying yes to both charges the full pack price and fills your quiver with what fits.
  B or No backs out.
- Hovering the item shows the shop's usual description, with the usual pack's multiplied price.

## Golden bugs

- **Catch bugs with the clawshot or boomerang:** a golden bug you grab with either one is caught
  as soon as it reaches you, and the "You got" scene plays with no need to pick it up. The
  boomerang carries the bug back as usual and the scene starts once it's back in your hand; with
  the clawshot it starts when the clawshot lets go of the bug.
- **Caught bugs stay gone:** in vanilla, a bug you've already caught keeps appearing and can be
  caught again for a heart. With this on, once a bug is in your collection (whether or not you've
  given it to Agitha) it no longer appears in Hyrule. Applies the next time its area loads.
  Agitha's house is unchanged.

## Agitha's rewards

In vanilla, Agitha gives a purple Rupee (50) for each golden bug and an orange Rupee (100) when
the bug completes a male/female pair. The **Agitha's rewards** setting picks the pair of Rupees
she hands you instead:

| Option | Single bug | Completed pair |
|---|---|---|
| Yellow (10) / Red (20) | yellow Rupee, 10 | red Rupee, 20 |
| Red (20) / Purple (50) | red Rupee, 20 | purple Rupee, 50 |
| **Purple (50) / Orange (100)** (default, vanilla) | purple Rupee, 50 | orange Rupee, 100 |
| Orange (100) / Silver (200) | orange Rupee, 100 | silver Rupee, 200 |
| Silver (200) / Gold (500) | silver Rupee, 200 | **Gold Rupee**, 500 |

- She hands over the actual Rupee of that color, and the "You got" message is the game's own
  for that Rupee, so it shows the right amount in every language.
- The **Gold Rupee** is new in this mod: a Rupee worth 500, tinted gold, with its own "You got a
  gold Rupee (500)!" message (in English for every language). It uses an empty reserved item slot,
  so the unused magic jars stay free for a mod that brings magic back. For now only Agitha gives
  it out.
- Her wallet rewards (the big wallet for your first bug, the giant wallet for all 24) are
  unchanged.
- Changes apply to the next bug you give her.

## Blue Potion Delay (when the toggle is on)

1. **Goron kid vendor (Kakariko):** no longer sells the Blue Potion. The slot is left empty and
   the cursor skips it.
2. **Castle Town shop:**
   - **Chudley's (before Malo Mart takes over):** unchanged from vanilla. The Blue Potion is on
     sale at its full (multiplied) price.
   - **Malo Mart, before City in the Sky is cleared:** the Blue Potion's spot shows the small
     sold-out crate sign with the red X. It can't be bought, and its text reads:
     > Blue Potion *(blue)*
     > The previous owner used to sell an expired and ineffective formulation. *(white)*
     > New formulation soon! *(red)*

     Pressing A on the sign makes the shopkeeper bow and apologize:
     > We are terribly sorry, our alchemists
     > are working hard to offer you a new formulation.
     > We'll update you soon! *(red)*
3. **After City in the Sky is cleared:** the Blue Potion is back on sale at Malo Mart, and the
   postman brings Malo Mart's letter again, unread, now titled "A new healing potion!":
   > Heroes, we are expanding our inventory at the Malo Mart!
   > Come see a new and more potent formulation of a healing potion for yourself!
   > Don't miss its heavenly effect, never before seen in this land!
   > See you soon!
   > *(red, centered)* Malo Mart

Shop changes take effect the next time you enter the shop's area. The Magic Armor Delay works
the same way: after the Temple of Time, the Magic Armor goes on sale and Malo Mart's letter comes
back as "A legendary treasure!".

## Known limitations

- Price text changes apply to English and Japanese text, capacity text to English only. The custom shop sign, the arrow
  pack talk and the Malo Mart letter are in English for every game language.
- The pack choice works in shops that put arrows on a shelf (Malo Mart and similar). Vendors
  that sell arrows only through conversation are unchanged.
- With a custom quiver size that isn't 30 / 60 / 100, Dusklight's gear menu may show the wrong
  quiver icon. That's the game's own check, not this mod.

Found a problem? Report it with a screenshot and what you were doing.

## Changes in v2.6.0

- **Reworked presets** (full table in `economy_presets.md`):
  - **Average** (the default) is tuned for Dusklight's x4 damage. It has real-world inflation,
    full Rupee drops and Gengle's Gold Rupee. Its Magic Armor has no drain, costs 10 Rupees per
    quarter heart (a quarter of them dropped back) and blocks 75% of each hit.
  - **Fortunate** is no longer vanilla. It's a step richer than Average. Endowed and Rich move
    up a step too, and the armor gets cheaper and stronger up to Wealthy, where it's free.
  - New **Vanilla** preset: the game as shipped, with the vanilla 300 / 600 / 1,000 wallets.
  - Every setting's default is now Average's value. A saved Custom choice stays Custom.
- **Rupees in chests** replaces Bigger Rupees in chests: Smaller (Poor, Struggling), Same
  (Average, Vanilla) or Bigger (Fortunate and up). Bigger now also bumps green and blue Rupees.
  If you had the old switch on, it becomes Bigger.
- **Magic Armor settings are tidied up:** the Mods panel shows one line on what the armor does,
  and the numbers are in a **Magic Armor details** window, with help text for each. Settings
  that don't apply are greyed out.

## Changes in v2.5.0

- **Bigger wallets are built in** (500 / 1,000 / 2,000) and always on, so Dusklight's Bigger
  Wallets option is no longer needed. Wallet sizes set by Custom Capacities still win.
- **Malo Mart's news comes in its own letter.** The Magic Armor and Blue Potion news no longer
  use extra letters (letter screens such as Twilit Essentials' only list the game's own letters).
  Malo Mart's grand-opening letter changes instead: once the Temple of Time is cleared it comes
  back unread as "A legendary treasure!", and after City in the Sky as "A new healing potion!".
- With **Magic Armor Delay** on, the grand-opening letter no longer mentions the armor, since
  Malo Mart can open before the Temple of Time. The armor letter's wording follows the armor's
  settings.
- **A Magic Armor that costs no Rupees** (no Rupees per hit and no drain) keeps working at 0
  Rupees, never gets heavy and never turns dormant blue. Its item-get and menu texts don't
  mention Rupees, and Malo Mart's price card praises its looks: "Its crimson and gold turn every
  head!"
- The Magic Armor's descriptions (item-get message, collection screen and Malo Mart's shelf and
  price card) follow its settings, and leave out what no longer applies (English text). All
  cases are in `docs/magic_armor_text.md`.
- New Magic Armor option, **No heaviness at 0 Rupees** (off by default, not part of any preset).
- **Rollgoal:** with real-world inflation (Average), the prize stays vanilla (10 Rupees, 1,000
  for clearing every course) while the fee goes up (8 with a US disc), so a win always pays
  more than it costs.
- **Preset changes:** Average keeps minigame payouts at 100%, and the Magic Armor's defense
  scales from 25% on Poor to 75% on Average.
- Builds for every platform Dusklight runs on: Windows (x64, ARM64), Linux (x86_64, ARM64),
  macOS (Apple Silicon, Intel), Android (ARM64) and iOS (ARM64).

## Changes in v2.4.0

- New **Economy** section at the top of the settings:
  - **Economy preset**: Poor, Struggling, Average (real-world inflation, the default),
    Fortunate (vanilla), Endowed, Rich, Wealthy or Custom. A preset sets every money setting at
    once (see the table below); changing one of them yourself switches to Custom.
  - A note that the presets are made for Dusklight's Bigger Wallets option or Custom
    Capacities: with vanilla wallets, some multiplied prices are more than the wallet holds (for
    example the Hylian Shield before the big wallet).

| Setting | Poor | Struggling | Average | Fortunate | Endowed | Rich | Wealthy |
|---|---|---|---|---|---|---|---|
| Prices | 250% | 200% | inflation | 100% | 100% | 100% | 100% |
| Rupee drop rate | 25% | 50% | 75% | 100% | 125% | 150% | 200% |
| Bigger Rupee drops | off | off | off | off | off | on | on |
| Bigger Rupees in chests | off | off | off | off | on | on | on |
| Agitha (single / pair) | Yellow / Red | Red / Purple | Purple / Orange | Purple / Orange | Orange / Silver | Orange / Silver | Silver / Gold |
| Gengle gives a Gold Rupee | off | off | off | off | on | on | on |
| Minigame payouts | 25% | 50% | 75% | 100% | 150% | 200% | 300% |
| Magic Armor drain speed | 200% | 150% | 125% | 100% | 75% | 50% | 25% |
| Magic Armor Rupees per quarter heart | 20 | 15 | 12 | 10 | 8 | 5 | 2 |
| Magic Armor lost Rupees dropped | 0% | 0% | 0% | 0% | 25% | 50% | 100% |
| Magic Armor defense | 50% | 75% | 100% | 100% | 100% | 100% | 100% |
| Blue Potion Delay | on | on | on | off | off | off | off |
| Magic Armor Delay | on | on | on | off | off | off | off |

- The Gold Rupee plays the full item-get fanfare instead of the big-Rupee jingle.
- New **Rupee Drops** options for grass, pots, rocks and enemies: **Rupee drop rate** (100% is
  vanilla; higher fills empty drops with the table's own Rupees, lower turns some Rupees into
  nothing) and **Bigger Rupee drops** (each Rupee one size up, up to silver).
- New option, **Gengle gives Gold Rupees** (off by default): once Jovani is freed, the Rupee
  his cat drops is gold on the ground and counts as a Gold Rupee (500) when you pick it up. Jovani's own Silver Rupee
  reward becomes a Gold Rupee too.
- New Magic Armor option, **Defense while worn** (100% is vanilla): how much of each hit the
  armor blocks. Below 100%, the rest comes off your hearts (at least a quarter heart), and you
  still pay the full Rupee toll. Poor sets 50% and Struggling 75%; the other presets keep 100%.
- New **Magic Armor** options: Rupee drain speed (100% is vanilla, about 3 a second),
  Rupees lost per quarter heart of damage (vanilla 10), and a share of the Rupees a hit takes dropped around Link to pick back up (off by
  default).
- The Blue Potion option is renamed **Blue Potion Delay**.
- New option, **Magic Armor Delay** (off by default): the Castle Town Malo Mart shows the empty
  armor stand until the Temple of Time is cleared. Its text reads "This legendary armor is being
  restored by our finest craftsmen. Coming soon!", and pressing A gets an apology from the
  shopkeeper. After the Temple of Time, the armor is on sale and the postman brings a "Magic
  Armor" letter from Malo Mart. Chudley's shop is unchanged.
  The vanilla Malo Mart opening letter then says "Magic Armor (Coming Soon) / Stay tuned,
  heroes!" instead of "Magic Armor (Limit 1) / Act fast, heroes!" (English text).
- New **Malo Mart donation goals follow the multiplier** (on by default): the Kakariko
  fundraising goals (1,000 for the bridge, 2,000 or 200 for the Castle Town shop) are multiplied
  like prices, and Malo Mart's text names the new amount.
- New **Hena's fishing hole fees follow the multiplier** (on by default): fishing (20), the canoe
  (100) and Rollgoal (5) cost the multiplied price, and Hena turns you away unless you can pay it.
- New **Minigames** section, **Minigame payouts** (100% is vanilla, 0-500%): the Rupees paid by
  Plumm's fruit game, Hena's Rollgoal and fishing up junk at the fishing hole.

## Changes in v2.3.0

- New: the **Gold Rupee**, worth 500, and a fifth Agitha option: Silver (200) / Gold (500).
- Arrow and bomb pack prices are rounded once, to the nearest Rupee, instead of rounding the
  per-arrow price up before the multiplier (which could add a Rupee or two).
- Prices in dialogue now also follow the multiplier on the Japanese version of the game.
- New option, **Real-world inflation (2006 to 2026)** (off by default): replaces the price
  multiplier with CPI inflation for your disc's region: NTSC-U 167%, PAL 154%, NTSC-J 119%,
  Korea 158%.
- New option, **Bigger Rupees in chests** (off by default): chest Rupees are one size up,
  10 > 20, 20 > 50, 50 > 100, 100 > 200 and 200 > 500 (Gold Rupee).

## Changes in v2.2.4

- The **Agitha's rewards** choice now shows in the Mods menu (it was missing in 2.2.1 to 2.2.3).
- A bug caught with the boomerang now gets its "You got" scene when the boomerang returns to
  Link, not the moment it's hit.

## Changes in v2.2.3

- The Malo Mart letter fits on one page, reads more smoothly, and is signed in red like
  Barnes's letters.

## Changes in v2.2.2

- Fixed the Malo Mart letter running off the paper: its lines are now wrapped to fit.

## Changes in v2.2.1

- Agitha's rewards are now one setting with four Rupee pairs, and she hands you the Rupee of the
  matching color: yellow / red, red / purple, purple / orange (vanilla) or orange / silver.

## Changes in v2.2.0

- Renamed from Shop & Vendor Rebalance to **Economy Overhaul** (same mod id; settings carry
  over). Delete the old `shop_vendor_rebalance.dusk`.
- New: Agitha's Rupee rewards for a bug and for a pair are adjustable.

## Changes in v2.1.0

- New: golden bugs can be caught with the clawshot or boomerang, and caught bugs stay gone (two
  settings, both on by default).

## Credits

The concept and scope of this mod were thought up by **ahrbro**. All of the code was developed
by **Claude** (Anthropic).

The icon was made by **ahrbro**, with the Hylia Serif font by **Artsy Omni** and the Rupee from
an HD texture pack for Twilight Princess.

## Building from source

This folder is a normal [mod-template](https://github.com/TwilitRealm/mod-template) project, and
all the logic is in `src/mod.cpp`. `cmake -B build && cmake --build build` produces
`build/mods/vendor_prices.dusk` for your platform. Pushing it to a GitHub repository runs
`.github/workflows/build.yml`, which builds every platform and merges them into one `.dusk`.
