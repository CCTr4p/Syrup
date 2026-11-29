# Syrup – vocal chain + pitch correction (VST3)

Řetěz: **Tune → Gate → EQ → Comp → De-ess → Drive → Double → Chorus → Delay → Verb → Haze → Limit**
Fialové codeine UI: stékající syrup, bubliny a tekutina, která stoupá podle hlasitosti. 5 presetů (Codeine Dream, Hard Tune, Dark Trap, Wide Pluto, Drowned Lean).

## Jak získat zkompilovaný plugin (bez instalace čehokoliv)
1. Vytvoř si na GitHubu prázdný repozitář a nahraj do něj celý obsah této složky (včetně skryté složky `.github`).
2. Otevři záložku **Actions** → workflow **Build Syrup** se spustí sám (nebo ho spusť ručně: *Run workflow*).
3. Po dokončení (cca 10–15 min) stáhni artefakt pro svůj systém: `Syrup-VST3-Windows`, `-macOS` nebo `-Linux`.

## Lokální build (volitelně)
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Syrup_VST3
```
Potřebuješ CMake 3.22+, Git a kompilátor (Visual Studio 2022 / Xcode / GCC). JUCE se stáhne automaticky.

## Instalace pro Audacity 4
Audacity 4 načítá **VST3** (Windows, macOS, Linux), na Macu i AU. VST2 nepodporuje.
Zkopíruj složku `Syrup.vst3` do:
- Windows: `C:\Program Files\Common Files\VST3\`
- macOS: `~/Library/Audio/Plug-Ins/VST3/` (u staženého nepodepsaného pluginu ještě `xattr -cr Syrup.vst3`)
- Linux: `~/.vst3/`

Pak v Audacity otevři správce pluginů, spusť **Rescan** a Syrup povol. Použij ho jako real-time efekt na stopě.

## Poznámky
- Latence je 15 ms (Tune), plugin ji hlásí hostiteli.
- Tune nezachovává formanty: při tvrdém nastavení (Speed 0) zní robotický T-Pain efekt, při extrémních korekcích je hlas „chipmunk/tmavý“.
- Delay se synchronizuje s tempem hostitele, pokud ho DAW posílá. Audacity ho nejspíš neposílá, tak se použije knob BPM.
- `tests/test_chain.cpp` a `tests/test_pitch.cpp` jdou přeložit samotným `g++ -std=c++17` (bez JUCE).
