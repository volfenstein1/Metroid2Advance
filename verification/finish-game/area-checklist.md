# Area and upgrade checklist

Each grid covers the 256 map coordinates in one World ROM bank. Read a screen number as row followed by column in hexadecimal. A **P** marks a placed upgrade or the Arachnus encounter that grants Spring Ball. **D** marks a transition index, **S** marks other screen data, and **.** marks a uniform tile screen with all four scroll directions blocked, no transition and no objects. Screen A:05 has a null layout pointer and is marked **X**. These symbols describe cartridge data. Traversal evidence for the recorded route is in the checkpoint reports.

The screen pointer, scroll flags and transition index come from offsets 0, 0x200 and 0x300 in each map bank. The spawn lists come from the bank 3 pointer table at 0x42E0. The checklist retains repeated layouts, shared pickup flags and placements in otherwise unused space.

## Bank 9

```text
  0123456789ABCDEF
0 SPPS...SSSSSSS..
1 SSSD...DSSSDSS..
2 SDPSSSPSS...SS..
3 S..SDSSSD...DSSS
4 S..SSSS.....SSSS
5 S..DDSD..SSSSSDD
6 S..SSSDSSSSSDSSS
7 D..S..SSSSS..S..
8 S..SP.DS.SS..P..
9 D..SS.SS.DS..S..
A S..SD.S......D..
B D..SS.SSSSSSSSS.
C D..SSSSSSSSSSSS.
D S..SSSSSD....SD.
E D..DDDD......DD.
F S..PSSS......SS.
```

## Bank A

```text
  0123456789ABCDEF
0 DSSSSXSDDSSDSSSS
1 SSSSSSSSSSSSSSSS
2 SDDSSSDSSSSSSSSS
3 SSSSSSSSSSDSSSSS
4 DDDDDSSSDSSSSSSS
5 SSSSDSSSSSSSSSSS
6 DSSSSSDSDSSSSSSS
7 SSSSSSSDSDSSSSSS
8 SDSDDDSSSSSSSSSS
9 SSSSSSSSDDSDSSDS
A DSDSSSDSSSSSDDSS
B SSSDDSSSSDSSSDSS
C SSSSSDDDSDSSSSDS
D SSSSSSSSSSSSSSSS
E DSDSSDDDSSSSSSSS
F SSSSDSSSDSSSDDDS
```

## Bank B

```text
  0123456789ABCDEF
0 SDSSDSSSSSSSSDDS
1 SDDDSDDSDSDSSSDS
2 SDSDDDDDDSDDDDDS
3 SDSSDDDSDDDDDSSS
4 DSSDDSSSSDSSDDDS
5 SDSSDSSDDDSSDSSS
6 SSDDDSSSDSSSSSSS
7 SSSSDDSSSDSSSSSS
8 DSDSSSSSSSSDSSSD
9 SSSSDSSDSSDDDSDD
A SDDSSSDSDDSDDDDS
B SSSSSSSSSSSSDDSS
C DSSDSDSDDDSDDSDS
D DDSSSSSSSSDDDDDS
E SSSDSSDDDDDSSDDS
F SDSSDDSSDDSSSDSD
```

## Bank C

```text
  0123456789ABCDEF
0 SSDDDDDSDSDSDDDS
1 SSDPDDDDSDSSSDDS
2 SDDSSDDDSSSSSSSS
3 SSSSSSSSDSDSDSSS
4 SDSSSDDDSSDSSSSS
5 SDSSDDSDDSSSSDSS
6 SSSSSSDSSSDSDDSS
7 SSSSDSDSDDDSSSSS
8 DDDSDDSSSSSSSSSD
9 SDSSSSSDSDDDSDSS
A SDDDSSDSSSSDSDSS
B SDSSDSSDSDSSSDSS
C SDDDSSSDDSDSDSSS
D DSSDSSSSDSSSSDSD
E SDDDDSDSDDSDSSSS
F SSSSDSSSDSSSSDSS
```

## Bank D

```text
  0123456789ABCDEF
0 DSSSDDSSSSSSSSSS
1 DDSDSSSSPDPDSSSS
2 DDSDSSDDSSSDSSSS
3 DDDDSSSDDDPDSSDS
4 SDDSPDDDSSSDPPDS
5 DDDDDDDDPDDDSSSS
6 PDSDSSSSSSSSSSSS
7 SSSDSDDPSPSSSSSS
8 PSSDSSSDSSSSSSSS
9 DPSDSSSDSSSSSSSS
A SSSSPDDDDDSSSSSS
B SSSSSSSSSDDSSSSS
C PDDSSDDPDDDSSSSS
D SSSSSDPPDPDSSSSS
E SSSSSSSSSSSSSSSS
F SSSSSSSSSSSSSSSS
```

## Bank E

```text
  0123456789ABCDEF
0 SDDDDDSDDSSSSSSS
1 SDDDSSSSSSDPSSSS
2 SDDSSSSSSSDPSSSS
3 SSDDDSSSSSDDSSSS
4 SSSSSSSSSSDDSSSS
5 SSSSDPSSSSPDSSSS
6 SPSSDPSSSSPDSSSS
7 SDSSDPSSSSPDSSSS
8 SPDDDDSSSSPDSSSS
9 SSSSSDSSDSDDSSSS
A PDDDDDPDDSDDSSSS
B PDDDDDDDSSSDSSSS
C SSSSSSSSSSSDSSSS
D SPSDSSSSSSSSSSSS
E SSSSSSSSSSSSSSSS
F SSSSSSSSSSSSSSSS
```

## Bank F

```text
  0123456789ABCDEF
0 DDDDSDSSSSSSSSSS
1 SDDDDDSSSSSSSSSS
2 SSSSSSSSSSSSSSSS
3 SSSSSSSSSSSSSSSS
4 SSSSSSSSSSSSSSSS
5 SSSSSSSSSSSSSDDS
6 SSSSSSSSSSDSDSSS
7 SSSSSDDDSSSSSSSS
8 SSSSSSSSSSSSSSSS
9 SSSSSSSSSSSSSSSS
A SSSSSSSSDDSSSSSS
B SDDSDDSSSSSDDDSS
C DDSDSSSSSSSSSSSS
D DSSDSSSSSSSSSSSS
E SDDSSDSSSSSSSSSS
F SSSSSSSSSSSSDSDD
```

## Screens reached on the ending route

The World replay from the supplied 16-Metroid save recorded Samus’ screen on every gameplay frame, using the active bank and the high bytes of her in-bounds coordinates. The 472 distinct coordinates below include travel through the final ship return. Earlier fresh-file checkpoints cover additional areas.

| Bank | Observed screen numbers (hex) |
| --- | --- |
| 9 | 02 03 11 12 13 14 21 22 23 31 32 33 43 52 53 63 70 71 73 74 80 83 84 90 93 94 9F A0 A3 A4 A5 B0 B1 B3 B4 C0 C1 C3 C4 D0 D3 D4 E0 E2 E3 E4 E5 EF F0 |
| A | 06 07 08 16 17 25 26 36 37 40 41 42 4F 50 60 65 66 67 68 69 6F 76 77 78 79 80 81 82 83 84 85 86 90 91 96 97 98 99 9A 9B 9C 9D 9E 9F A0 A1 A5 A6 AF B0 B1 B3 B4 B5 B8 B9 BA BB BC BD C0 C1 C5 C6 C7 C8 C9 CA CB CC CD CE CF D0 D1 D6 D7 E0 E1 E5 E6 E7 E8 EF F3 F4 F5 F7 F8 F9 |
| B | 01 02 04 05 40 41 42 43 44 45 48 49 4A 4B 4C 4D 4E 4F 50 51 52 53 54 55 56 57 58 59 5A 5B 5C 5D 61 62 63 64 65 66 67 68 69 74 75 76 80 8A 8B 8C 8D 8E 8F 96 97 98 99 9A 9B 9C 9D 9E 9F C0 C1 C2 C3 C4 CB CC CD CE CF D0 D1 D2 DF F0 F1 F2 F3 F4 F5 F6 F7 F8 F9 FA FB FC FD FE FF |
| C | 03 04 09 0A 0D 0E 0F 14 15 1A 1D 1E 25 26 2A 35 3A 3B 3C 44 45 46 47 4A 4B 4C 4D 53 54 56 5A 5D 5E 64 65 66 6A 6B 6C 6D 74 75 76 79 7A 7C 84 86 87 8A 8B 8C 8E 8F 94 96 97 99 9A 9B 9C 9D 9F A4 A6 A7 A9 AA AB AC AD AE AF B4 B6 B7 B8 B9 BA BB BC BD BF C6 C7 C8 C9 CA CB CC CD CF D6 D8 D9 DB DD DE DF E5 E6 E7 E8 E9 EA EB EC ED F7 F8 FC FD |
| D | 00 01 10 12 13 20 23 30 31 32 33 41 42 51 |
| E | 00 01 02 03 04 05 06 08 0A 0B 10 11 12 13 18 1A 1B 21 22 2A 2B 31 32 33 34 3A 3B 3C 49 4A 4B 5B 6B 7B 8A 8B 99 9A 9B A9 AA AB BB CB CC D3 E3 |
| F | 09 0A 0B 0C 0D 0E 19 1B 1C 1D 1E 29 2E 39 3E 49 4E 59 5E 69 79 7A 88 89 8A 96 97 98 A6 A7 A8 A9 AB AD B0 B1 B2 B3 B4 B5 B6 BB BC BD C0 C1 C2 C3 C4 CC CF D0 D1 D2 D3 D4 DC DF E0 E1 E2 E3 E4 E5 E6 EC FC FD FE |

## Upgrade placements

The file-1 flag comes from the verified final pillar save at one Metroid. World routine 01:7A6C writes 64 flag bytes per bank starting at SRAM B000. A value of 02 marks a collected persistent object. A shared flag covers every placement with the same bank and slot. The beam stations can be used repeatedly. The ending route picked up Ice and Plasma.

| Screen | Upgrade | Local X,Y | Spawn number | Final pillar save |
| --- | --- | --- | --- | --- |
| 9:01 | Missile Tank | 88,18 | 65 | Flag clear |
| 9:02 | Energy Tank | 48,18 | 67 | Flag clear |
| 9:22 | Energy Tank | 78,B8 | 60 | Collected |
| 9:26 | Missile Tank | C8,18 | 66 | Flag clear |
| 9:84 | Missile Tank | E8,E8 | 61 | Flag clear |
| 9:8D | Missile Tank | 48,A8 | 62 | Collected |
| 9:F3 | Missile Tank | 20,B0 | 63 | Flag clear |
| C:13 | Spider Ball Item | 48,C8 | 60 | Collected |
| D:18 | Missile Tank | B8,E8 | 60 | Flag clear |
| D:1A | Missile Tank | 48,E8 | 61 | Flag clear |
| D:3A | Energy Tank | 58,78 | 62 | Collected |
| D:44 | Bomb Orb | 5C,60 | 63 | Collected |
| D:44 | Missile Tank | A8,C8 | 7A | Collected |
| D:4C | Missile Tank | B8,E8 | 65 | Collected |
| D:4D | Missile Tank | 68,58 | 66 | Flag clear |
| D:4D | Missile Tank | 78,E8 | 67 | Flag clear |
| D:58 | Ice Beam Orb | 5C,60 | 0F | Repeatable beam |
| D:60 | Varia Orb | 48,E8 | 69 | Collected |
| D:77 | Missile Tank | A8,B8 | 6C | Flag clear |
| D:79 | Missile Tank | A8,B8 | 6C | Flag clear |
| D:80 | Missile Tank | 98,48 | 78 | Collected |
| D:91 | Missile Tank | 38,28 | 6D | Flag clear |
| D:A4 | Wave Beam Orb | 5C,60 | 0F | Repeatable beam |
| D:C0 | Arachnus / Spring Ball | 4C,B0 | 70 | Flag clear |
| D:C7 | Missile Tank | 68,58 | 72 | Flag clear |
| D:C7 | Missile Tank | 78,E8 | 73 | Flag clear |
| D:D6 | Missile Tank | B8,E8 | 7B | Flag clear |
| D:D7 | Missile Tank | 18,E8 | 74 | Flag clear |
| D:D7 | Energy Tank | 18,58 | 77 | Flag clear |
| D:D9 | High Jump Boots Orb | 5C,60 | 75 | Flag clear |
| E:1B | Missile Tank | 88,C8 | 60 | Flag clear |
| E:2B | Screw Attack Orb | 5C,60 | 61 | Collected |
| E:55 | Missile Tank | 78,B8 | 6D | Flag clear |
| E:5A | Plasma Beam Orb | 5C,60 | 0F | Repeatable beam |
| E:61 | Space Jump Orb | 5C,60 | 63 | Collected |
| E:65 | Energy Tank | 38,68 | 64 | Collected |
| E:6A | Spazer Orb | 5C,60 | 0F | Repeatable beam |
| E:75 | Missile Tank | 20,28 | 6E | Flag clear |
| E:7A | Wave Beam Orb | 5C,60 | 0F | Repeatable beam |
| E:81 | Spazer Orb | 5C,60 | 0F | Repeatable beam |
| E:8A | Ice Beam Orb | 5C,60 | 0F | Repeatable beam |
| E:A0 | Plasma Beam Orb | 5C,60 | 0F | Repeatable beam |
| E:A6 | Missile Tank | 80,A8 | 70 | Collected |
| E:B0 | Energy Tank | A8,58 | 6A | Collected |
| E:D1 | Ice Beam Orb | 2C,60 | 0F | Repeatable beam |
