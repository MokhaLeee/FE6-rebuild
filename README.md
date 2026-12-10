# FE6-rebuild

This is a **rebuild** of Fire Emblem: Fūin no Tsurugi (a.k.a. Fire Emblem: The Binding Blade).

The whole game is compiled from C sources instead of patched from the retail binary, which
keeps the original content intact while new systems are built on top of it.

## Quick setup

- get a copy of the original rom (still required for every build for now), put it in this folder and name it `fe6-base.gba`.

```bash
# devkitPro toolchain (devkitARM, libgba, grit, gbafix)
wget https://apt.devkitpro.org/install-devkitpro-pacman
chmod +x install-devkitpro-pacman
sudo ./install-devkitpro-pacman
sudo dkp-pacman -S gba-dev

# host tools
sudo apt update
sudo apt install -y build-essential libpng-dev \
    python3-pyelftools python3-requests python3-numpy python3-pil
./build_tools.sh

# environment (add to ~/.bashrc)
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
export PATH=$DEVKITPRO/tools/bin:$PATH

# make
make all
```

## Features

What a player gets that vanilla FE6 does not. The systems below are in place; the content
spread (who learns what, and when) is still being tuned into the campaign.

### Skills

- Every unit carries a small set of skills: up to two from its class and up to two from
  the character, listed with icons on the status screen.
- Some fire on their own in combat (blows, stances, hit and damage modifiers, MP gained
  on a kill); others are used from the unit's **Skill** command on the map (healing focus
  is the first one).
- In map battles the skill that fires is announced with an icon and a short cut-in:
  attacker first, then defender.

### Magic and MP

- Characters learn spells by level and cast them from the **B.Mag** command without
  equipping a tome; each hit costs **MP**. Tomes can still be equipped and used as usual.
- Every playable unit has an MP pool, shown on the status screen and in the battle
  animation gauge. It refills at the start of every chapter and recovers a little at the
  start of each turn.
- MP is shared between spells and combat arts, so the two compete for the same budget.
  Cost-reduction skills and auras (3 / 2 / 1 tiles away = −1 / −2 / −3) apply to both.

### Combat arts

- An art turns one attack into a technique: extra might, hit or crit; effective damage
  against a class; magic damage; a forced follow-up; extra range; or a debuff on the
  target.
- The **Art** command picks a weapon first, then hands over to the normal target
  selection. **SELECT** cycles through the arts that weapon grants, ending on "no art"
  (a plain attack). The name plate beside the forecast shows the current art and its real
  MP price, and **R** shows its description.
- MP is the main cost and is paid once per attack (so a forced double does not double it);
  weapon durability is the secondary one (an art wears the weapon like a normal attack).

### Progression

- The level cap is **99** instead of 20, and promotion keeps the current level instead of
  resetting it to 1, so a late promotion costs no progress.
- MP pools differ by class, with per-character adjustments.

### Battle rules

- Skills can raise or lower damage, hit, avoid and crit, extend weapon range, drain HP
  or heal the wielder.
- Weapons can pay HP per hit (the Devil Axe pays 20 HP), shown as a floating number and a
  draining bar in both the map and the battle animation.
- Combat arts can leave stat debuffs on the target (DEF down, SPD down, ...); they decay by
  one point each turn.

### Presentation

- The HP bar is drawn in four colour tiers (green, yellow, red, purple), so a high-HP unit
  reads its tier at a glance; the gauge also carries a live **MP** row.
- Map battles show the skill that fires each round, and magic drains the MP gauge as it is
  paid.
- Some characters can have their own battle animations; Lilina's mage and sage animations
  are the first.
- The unit status screen is rebuilt: a unit card with portrait and description, plus pages
  for personal data, items and weapon experience, with growth-rate coloured stats, help
  boxes and a variant for the prep screen.

## For developers

- Player-facing design notes: `docs/game-design/` (combat arts, MP skills, skill
  distribution) and `docs/` (gaiden magic, level cap 99 / promotion, map rendering, banim,
  ...).
- Known issues: `docs/known-issues.md` (problems we know about and are deliberately
  deferring; add new ones there instead of leaving them in commit messages).
- Implementation design notes: `docs/develop-notes/` (memory-adjacent systems, prep UI, data layout).
- Module notes: `src/Core/*/README.md`, `src/Common/*/README.md`, `src/Test/README.md`.
- Test harness and testmenu: `tools/emu/SKILL.md`, `docs/develop-notes/testmenu-roadmap.md`.
- Upstream decomp sync state: `docs/upstream-sync.md`.
