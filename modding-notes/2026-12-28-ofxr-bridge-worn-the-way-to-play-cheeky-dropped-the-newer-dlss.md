# 2026-12-28: OFXR-Bridge worn for the first time and chosen as the way to play; Cheeky dropped; the newer DLSS in

/ms, Opus, Tefa in the real headset (Virtual Desktop, 72 Hz), b205, 00:20 to 01:12. IDs: SH2-075, SH2-170, SH2-173, SH2-092; dropped: SH2-074, SH2-175.

## 1. OFXR-Bridge 0.5.1 at its defaults (Hybrid 2X), named save `very-beginning-car-park` `[verified-live 2026-12-28, n=2 starts]`

- Its own count: 35.1 to 35.8 drawn, 71.2 to 72.4 shown, delay 57.7 to 61.4 ms. Our heartbeat 27.8 to 28.0 ms.
- Tefa: "absolutely incredible so far! and not smeary"; "a solid 72"; "my hands look ok and they don't feel late"; running round at inner 67: "one little drop, just one" (our 5-second averages stayed at 28.0 or under; cause not found).
- Off (F7) against on: the smear is there with it off too, so it is DLSS; the quick head turn (the picture's edge comes into view) is "slightly worse on, but not by much at all": its delay is a small part, the main cause is open. Untried: 90 Hz; a wider picture than the view.
- Decision: "that is going to be our way of playing it. i cannot stand SSW and AFW was cool but not good enough in the end".

## 2. Inner picture 58 against 67, live `[measured, 4 readings each, Tefa moving]`

The card 61 to 66 % busy at 58, 68 to 77 % at 67; video memory 13.65 to 14.3 GB; still 72 shown. The grid on the walls is weaker at 67; the smear "about the same". 67 stays while OFXR-Bridge is used.

## 3. DLSS 310.7 model 11 (K) + Cheeky 0.7.0 (centre 55 x 45 %, edges 0.75) + OFXR-Bridge `[verified-live 2026-12-28, n=1 start]`

The three run together, no crash. Tefa: "there is a clear box i can see after which things get blurry and the transition is really noticable": Cheeky dropped, uninstalled (profile files, OpenXR layer: 0 left). "game still smooth and looks great." One reading of OFXR-Bridge in a paused cutscene: 35.2 drawn, 68.2 shown, delay 81.8 ms (n=1). DLSS 310.7 with model 11 stays in; Tefa (01:3x): the smear is the "same, but the picture looked FAR better and was still running at 72fps, so that must stay". So the smear's cause is open.

## 4. What may be shipped `[inferred-static]`

The OFXR-Bridge zip is GPL-3.0 for its own code but also holds NVIDIA's DLSS-G file and PureDark's AFW file under their own terms. So the installer downloads it from the maker's page. The older note "we may ship the zip unchanged" is withdrawn.

## 5. The missing fade into cutscenes

The log at the graveyard gate (01:04:56) shows our own black put back over the game's fade in 30 of 60 views; the game's fade was to 0.19 0.20 0.20 (fog grey). Our start fade hides the game's. Not changed yet; Tefa said yes to the game's own fade at the start, black only where it has none.

Logs: "D:/SH2 builds/recon-raw/2026-12-28-ofxr-first-wearing" (run 2); run 1 is on the Gold Digger shelf (2026-12-28_00-52-15). Run 1 ended with 0xC0000409 while the game was already closing: the known harmless one (F-328).
