#!/usr/bin/env bash
# testmenu 测试 runner。
#
#   ./tools/emu/testmenu-tests.sh                 # 跑全部 case
#   ./tools/emu/testmenu-tests.sh --list          # 列出 case
#   ./tools/emu/testmenu-tests.sh --case 4        # 只跑 case 4
#   ./tools/emu/testmenu-tests.sh --clean         # 清掉输出
#   ./tools/emu/testmenu-tests.sh other.gba       # 测指定 ROM
#
# 用例实现：tools/emu/testmenu/cases/*.sh
# 公共断言：tools/emu/testmenu/lib.sh
set -uo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)

. "$HERE/testmenu/lib.sh"

. "$HERE/testmenu/cases/01-start-game.sh"
. "$HERE/testmenu/cases/02-test-root.sh"
. "$HERE/testmenu/cases/03-game-chapter1.sh"
. "$HERE/testmenu/cases/04-save-write-load.sh"
. "$HERE/testmenu/cases/05-save-cross-run.sh"
. "$HERE/testmenu/cases/06-battle-banim.sh"
. "$HERE/testmenu/cases/07-prep-screen.sh"
. "$HERE/testmenu/cases/08-prep-menu.sh"
. "$HERE/testmenu/cases/09-prep-sortie.sh"
. "$HERE/testmenu/cases/10-prep-helpbox.sh"
. "$HERE/testmenu/cases/11-prep-statscreen.sh"
. "$HERE/testmenu/cases/12-mss-statscreen.sh"
. "$HERE/testmenu/cases/13-prep-save-map.sh"
. "$HERE/testmenu/cases/15-save-corrupt.sh"
. "$HERE/testmenu/cases/16-level-cap.sh"
. "$HERE/testmenu/cases/17-level-map.sh"
. "$HERE/testmenu/cases/18-ending-character.sh"
. "$HERE/testmenu/cases/19-save-suspend.sh"
. "$HERE/testmenu/cases/20-combat-art.sh"
. "$HERE/testmenu/cases/21-prep-start.sh"
. "$HERE/testmenu/cases/22-solo-anim.sh"

CASE_KEYS=(1 2 3 4 5 6 7 8 9 10 11 12 13 15 16 17 18 19 20 21 22)
CASE_FUNCS=(
	case_01_start_game
	case_02_test_root
	case_03_game_chapter1
	case_04_save_write_load
	case_05_save_cross_run
	case_06_battle_banim
	case_07_prep_screen
	case_08_prep_menu
	case_09_prep_sortie
	case_10_prep_helpbox
	case_11_prep_statscreen
	case_12_mss_statscreen
	case_13_prep_save_map
	case_15_save_corrupt
	case_16_level_cap
	case_17_level_map
	case_18_ending_character
	case_19_save_suspend
	case_20_combat_art
	case_21_prep_start
	case_22_solo_anim
)
CASE_TITLES=(
	"start-game         开机 → Start Game → 章节"
	"test-root          顶层 → Test → Back → 顶层"
	"game-chapter1      顶层 → Test → Game → Chapter 1"
	"save-write-load    顶层 → Test → Save → Write + Load"
	"save-cross-run     跨进程 Write → 重启 → Load"
	"battle-banim       Test Chapter → Prep → 出撃 → banim GDB 断点"
	"prep-screen        Test Chapter → Prep 准备画面"
	"prep-menu          Prep 子菜单 Unit Select / Item Edit"
	"prep-sortie        Test Chapter → Prep → 出撃 → 地图"
	"prep-helpbox       Prep → R → 帮助框"
	"prep-statscreen    Unit Select → R → Statscreen"
	"mss-statscreen     Sortie → Map R → MSS"
	"prep-save-map      Prep → 記録する / マップを見る"
	"save-corrupt       Save Corrupt Check"
	"level-cap          System → Level Cap 自检"
	"level-map          Test Chapter → Prep → 出撃 → Map Test（真实按键攻击 → 升级）"
	"ending-character   Test → Game → Character Ending 结局流程"
	"save-suspend       Save → Suspend 写读"
	"combat-art          Test → Combat → Combat Art → 自检 / 真实战斗（代码驱动）"
	"prep-start          Test Chapter → Prep → 主菜单直接 START → 地图"
	"solo-anim           Test → Combat → Solo Anim（solo 战斗动画设置画面）"
)

usage() {
	cat <<EOF
用法: $0 [--list] [--case N] [--clean] [ROM]

  --list       列出 case
  --case N     只跑第 N 个 case（用 --list 查看）
  --clean      只清掉 $OUT
  ROM          默认 fe6re.gba
EOF
}

CLEAN=0
LIST=0
ONLY=""
ROM=""

while [ $# -gt 0 ]; do
	case "$1" in
	--clean)
		CLEAN=1
		shift
		;;
	--list)
		LIST=1
		shift
		;;
	--case)
		[ $# -ge 2 ] || { usage >&2; exit 2; }
		ONLY=$2
		shift 2
		;;
	-h|--help)
		usage
		exit 0
		;;
	-*)
		usage >&2
		exit 2
		;;
	*)
		ROM=$1
		shift
		;;
	esac
done

ONLY=${ONLY#0}

if [ "$CLEAN" = "1" ]; then
	rm -rf "$OUT"
	echo "已清理测试输出：$OUT"
	exit 0
fi

if [ "$LIST" = "1" ]; then
	for i in "${!CASE_KEYS[@]}"; do
		printf '%s  %s\n' "${CASE_KEYS[$i]}" "${CASE_TITLES[$i]}"
	done
	exit 0
fi

ROM=${ROM:-$ROOT/fe6re.gba}
SYM="${ROM%.gba}.sym"

testmenu_init "$ROM" "$SYM"

echo "== ROM: $ROM"

MATCHED=0
for i in "${!CASE_KEYS[@]}"; do
	if [ -z "$ONLY" ] || [ "$ONLY" = "${CASE_KEYS[$i]}" ]; then
		"${CASE_FUNCS[$i]}"
		MATCHED=1
	fi
done

if [ "$MATCHED" = "0" ]; then
	echo "未知 case: $ONLY" >&2
	exit 2
fi

testmenu_summary
