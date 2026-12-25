# Packaging for the weather station

A snug cardboard box with a custom thermocol (EPS) insert, cut from flat sheets. Any box maker can make the box, and the sheets need no mould.

> **This is a design. No box or sheet has been cut, and nothing has been drop-tested.** Make one by hand from the paper patterns first, try the fit, and change what does not suit.

![The open box from above, with the weather station and its parts in their pockets](../docs/images/packaging_open.png)

![The package taken apart: top sheet, contents, pocket sheets, bottom sheet and box](../docs/images/packaging_exploded.png)

## The box

| | |
|---|---|
| Inside | 410 x 400 x 210 mm |
| Outside, about | 423 x 413 x 236 mm |
| Type | Regular slotted box, FEFCO 0201, closed with tape |
| Cardboard | 5-ply (B and C flute, about 6.5 mm) |
| Weight when packed, estimated | 3.0 kg. By volume (÷ 5000) a courier may count 8.2 kg |

[`box.dxf`](box.dxf) is the flat box for the box maker. Red is cut and blue is creased. Allowances for the creases differ between machines, so let the maker check the inside size.

## The thermocol sheets

| Sheet | Thickness | File |
|---|---|---|
| 1. Bottom sheet | 26 mm | [`1_bottom_sheet_26mm.dxf`](foam/1_bottom_sheet_26mm.dxf) |
| 2. Pocket sheet | 18 mm | [`2_pocket_sheet_18mm.dxf`](foam/2_pocket_sheet_18mm.dxf) |
| 3. Pocket sheet | 65 mm | [`3_pocket_sheet_65mm.dxf`](foam/3_pocket_sheet_65mm.dxf) |
| 4. Pocket sheet | 10 mm | [`4_pocket_sheet_10mm.dxf`](foam/4_pocket_sheet_10mm.dxf) |
| 5. Pocket sheet | 14 mm | [`5_pocket_sheet_14mm.dxf`](foam/5_pocket_sheet_14mm.dxf) |
| 6. Pocket sheet | 40.5 mm | [`6_pocket_sheet_40p5mm.dxf`](foam/6_pocket_sheet_40p5mm.dxf) |
| 7. Pocket sheet | 10.5 mm | [`7_pocket_sheet_10p5mm.dxf`](foam/7_pocket_sheet_10p5mm.dxf) |
| 8. Top sheet | 26 mm | [`8_top_sheet_26mm.dxf`](foam/8_top_sheet_26mm.dxf) |

All sheets are 410 x 400 mm, density 15 kg/m³. Sheet 1 goes in first. Each sheet is cut straight through, with a hot wire, a CNC cutter or a sharp knife. If a thickness is not sold, glue thinner sheets together with a glue made for EPS. Other glues dissolve it. Some sheets have narrow bridges, so handle them with care.

[`templates_full_size.pdf`](templates_full_size.pdf) has the box, what is printed on it, and every sheet at full size. Print it at 100 % and check the 100 mm line first. [`foam/stl`](foam/stl) has the sheets as 3D models.

The pockets follow the product with 0.5 mm of play. The wider notches are for your fingers. The holes in the top and bottom sheets are on purpose too: the product rests on the foam around them. Without them the foam would be too stiff for such a light product, so do not fill them.

## What goes in

| Pocket | Contents |
|---|---|
| Weather station | The rain part with its tipping bucket |
| Radiation shield | The part itself, in a thin bag |
| Wind plate with solar case | With the electronics and the battery |
| Three-cup rotor | The part itself, in a thin bag |
| Wind vane | The part itself, in a thin bag |
| Mast with bearing seats | The part itself, in a thin bag |
| Vane mast | The part itself, in a thin bag |
| Pole socket (2 pockets) | The part itself, in a thin bag |
| Screws and bolts | Bolts, nuts, bearings, spacers, balance bolt, steel rope and clamps |

The steel pipe frame and its wall clamps are not in this package. Buy them near the site. A USB charger and cable are not included.

## Before you pack

1. Test the unit, and let it dry and cool.
2. Charge the battery to about 30 %, not full.
3. **Switch it off.** Open the hood, pull the battery's plug, and cover the plug with tape. Close the hood again. The customer plugs it in before mounting it.
4. **Protect the temperature and humidity sensor.** Fumes from foam, tape and plastic bags can disturb it. Put the radiation shield in a sealed metallised bag, not a pink antistatic one. Smooth the bag flat, because the pocket is close.
5. Put every cable in a polypropylene or paper bag. Soft PVC cable and thermocol damage each other when they touch for a long time.
6. Keep magnets away from each other, from cards and from steel parts. Put loose magnets together in pairs.
7. Hold the tipping bucket still with a piece of soft foam. Write on the card that it has to come out.

## Packing

1. Fold the box and tape its bottom.
2. Glue sheets 1 to 7 on top of each other with a glue made for EPS. That holds narrow bridges in place and saves time later.
3. Put the glued block in, with sheet 1 at the bottom.
4. Put every part in its pocket. Do not press: if it needs force, trim the foam.
5. Lay a card on top with the first steps, how to switch it on, and a link to this repository.
6. Put in the top sheet, sheet 8. The flaps should close flat, without bulging.
7. Close the box with tape and shake it. Nothing may move.

## How well it protects

The weather station sits 25 mm or more from the cardboard on every side. In a fall from 76 cm, the usual test height for parcels under 10 kg, the weather station would feel about 80 to 90 g on most sides, by our calculation, and more on its bottom (210 g) and its front (190 g). Look at those sides first in a drop test. Left, right, front and back are as on the paper patterns.

The calculation is for the first part in the table above alone, with foam that crushes at 100 kPa. It has not been tested. [How it was worked out](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md#how-well-it-protects)

## Sending the battery

The box holds one lithium battery (503035, 500 mAh, 1.9 Wh), built into the product. For shipping that is **UN 3481, lithium ion batteries contained in equipment**. The battery is small enough for the simpler rules that carriers have for small batteries. The box has a space for the battery mark, which is needed in some cases.

Rules change every year and carriers add their own. **Ask the carrier before you send one,** above all by air. [What we found](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md#sending-the-battery)

## Before you sell it

Fill in the maker's panel on the box. Check the rules for thermocol in your state, and do real drop tests. The [common packaging notes](https://github.com/boodskap/lora-receiver/blob/main/packaging/COMMON.md) cover all of this, and materials that can replace thermocol.
