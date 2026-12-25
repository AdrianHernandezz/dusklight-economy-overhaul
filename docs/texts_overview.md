# Economy Overhaul: item-get texts and letters

What the mod shows in game (English), as of the next test build. Line breaks are as in game.
`/` marks a line break inside a quote.

## Item-get texts

### Magic Armor ("You got the Magic Armor!")

The opening stays vanilla. Everything from "Wear it and your Rupees…" is rebuilt from your
settings, unless the vanilla sentence is still true. The vanilla sentence stays when defense is
100%, the armor costs Rupees (per hit or by draining), and "No heaviness at 0 Rupees" is off.

**First part, when the armor uses Rupees** (per hit or by draining):

| Defense | Hits cost Rupees | Hits cost nothing |
|---|---|---|
| 100% | vanilla: "…protect you, so if you get hit, / you lose Rupees, not health." | vanilla wording (see above) |
| 1–99% | "Wear it and your Rupees will / become magical. The armor will / soften blows, so if you get hit, / you lose Rupees and less health." | "…The armor will / soften every blow." |
| 0% | "…The armor won't / protect you, so if you get hit, / you lose Rupees and health." | "…The armor won't / protect you from hits." |

**First part, when the armor uses no Rupees** (no cost per hit, no drain):
- 100%: "Wear it and the armor will / protect you from every hit."
- 1–99%: "Wear it and the armor will / soften every blow."
- 0%: "The armor won't protect you / from hits."

**Ending:**
- Normal: "If you run out of Rupees, the / armor will go dormant and your / movement will become impaired." (vanilla)
- With "No heaviness at 0 Rupees": "If you run out of Rupees, the / armor will go dormant."

**With your current settings** (100% defense, no cost per hit, no drain, no heaviness on):
"Wear it and the armor will / protect you from every hit. If you run out of Rupees, the /
armor will go dormant."

Menu description and shelf variants: see [magic_armor_text.md](magic_armor_text.md).

### Gold Rupee (Agitha's reward, Gengle)
"You got a **gold Rupee (500)**!" (the name in gold), replacing the empty vanilla slot.

### Capacities (wallets, quivers, slingshot)
The vanilla texts with the number swapped for the real capacity:
- "You got the big wallet!" 600 → 1,000; "You got the giant wallet!" 1,000 → 2,000
  (the mod's bigger wallets, or your Custom Capacities numbers). The gear menu's Wallet / Big
  Wallet / Giant Wallet descriptions match (500 / 1,000 / 2,000).
- Hero's Bow 30, big quiver 60, giant quiver 100, and the gear menu's quivers: the real quiver size.
- Slingshot 50 (item-get and item menu): the real pellet limit.
Only the number changes; the rest is vanilla.

## Letters (all from Malo Mart)

All of the mod's news arrives in Malo Mart's own letter (the vanilla "Heroes, come together!" slot),
because letter screens such as Twilit Essentials' Collection only list the game's 16 letters. When
the news changes, a letter you already got is taken back and the postman brings it again, unread
and at the top of the list. It replaces the earlier text in the list.

### 1. Grand opening (Castle Town branch opens)
- **Magic Armor Delay off:** vanilla, ending "!GRAND OPENING SPECIAL! / Magic Armor (Limit 1) / Act fast, heroes!"
- **Magic Armor Delay on:** no armor mention: "Malo Mart, the hero of discounts, / is finally open
  in Castle Town! / We've got all you need for that / upcoming trip, and we offer it at /
  unbelievable prices! / / Come see us soon, heroes!"

### 2. "A legendary treasure!" (Magic Armor Delay on, after the Temple of Time)
"Heroes, a legendary treasure / has arrived at the Malo Mart! / / The Magic Armor is restored and /
ready to shield you with the / power of your Rupees! / / Only the bravest wallets / need apply! /
See you soon! / **Malo Mart**"
When the armor uses no Rupees (no cost per hit, no drain), the middle reads "ready to shield you
from / harm!"

### 3. "A new healing potion!" (Blue Potion Delay on, after City in the Sky)
"Heroes, we are expanding our / inventory at the Malo Mart! / / Come see a new and more potent /
formulation of a healing potion / for yourself! / / Don't miss its heavenly effect, / never before
seen in this land! / See you soon! / **Malo Mart**"
