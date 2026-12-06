#!/usr/bin/env bash
# 20/20: Test -> Combat Art -> Self Test / Battle Test.
#
# Both cases drive the combat art code themselves: the self test runs the whole
# API synchronously from the menu (no chapter, no input), the battle test starts
# the test chapter and runs four real battles from the turn-1 event.  This
# script only walks the menu and reads the probe.

case_20_combat_art() {
	local log_self="$OUT/20-combat-art-self.log"
	local log_battle="$OUT/20-combat-art-battle.log"
	local state flags v0 v1 v2 v3 case_id

	echo "== 20 testmenu: Test → Combat Art → Self Test / Battle Test"

	# 顶层：Start Game -> Test（DOWN, A）
	# TestRoot：Game -> Combat Art（DOWN x5, A；Combat Art 在 Ending 之后）
	# CombatArt：Self Test（A）
	# --probe 顺序：1 state, 2 flags, 3 value0(amt), 4 value1(cid),
	#               5 value2(max range), 6 value3(first fail), 7 case id
	"$RUN" "$ROM" --quiet --frames 4000 \
		--sym "$SYM" \
		--hold 300:DOWN:5 \
		--hold 400:A:5 \
		--hold 500:DOWN:5 \
		--hold 600:DOWN:5 \
		--hold 700:DOWN:5 \
		--hold 800:DOWN:5 \
		--hold 900:DOWN:5 \
		--hold 1000:A:5 \
		--hold 1200:A:5 \
		--probe "gTestMenuProbe+0x05:8" \
		--probe "gTestMenuProbe+0x0A:16" \
		--probe "gTestMenuProbe+0x0C:32" \
		--probe "gTestMenuProbe+0x10:32" \
		--probe "gTestMenuProbe+0x14:32" \
		--probe "gTestMenuProbe+0x18:32" \
		--probe "gTestMenuProbe+0x07:8" \
		--stats 3000 \
		--out "$OUT" >"$log_self" 2>&1

	assert_completed "$log_self" "Combat Art → Self Test 流程无崩溃"

	state=$(probe_n_at "$log_self" 3000 1)
	flags=$(probe_n_at "$log_self" 3000 2)
	v0=$(probe_n_at "$log_self" 3000 3)
	v1=$(probe_n_at "$log_self" 3000 4)
	v2=$(probe_n_at "$log_self" 3000 5)
	v3=$(probe_n_at "$log_self" 3000 6)
	case_id=$(probe_n_at "$log_self" 3000 7)

	if [ "$state" = "3" ] && [ "$flags" = "0" ] &&
	   [ "$v0" = "1" ] && [ "$v1" = "13" ] && [ "$v2" = "4" ] &&
	   [ "$v3" = "0" ] && [ "$case_id" = "14" ]; then
		ok "Combat Art 自检通过（state=$state, fails=$flags, art=$v1, max_range=$v2）"
	else
		bad "Combat Art 自检失败（state=${state:-?}, fails=${flags:-?}, amt=${v0:-?}, art=${v1:-?}, max_range=${v2:-?}, first_fail=${v3:-?}, case=${case_id:-?}）"
	fi

	# Combat Art -> Battle Test：进测试章节，turn-1 事件里直接跑真实战斗。
	# --probe 顺序：1 state, 2 flags, 3 value0(art atk), 4 value1(plain atk),
	#               5 value2(art uses), 6 value3(check bits), 7 case id
	"$RUN" "$ROM" --quiet --frames 30000 \
		--sym "$SYM" \
		--hold 300:DOWN:5 \
		--hold 400:A:5 \
		--hold 500:DOWN:5 \
		--hold 600:DOWN:5 \
		--hold 700:DOWN:5 \
		--hold 800:DOWN:5 \
		--hold 900:DOWN:5 \
		--hold 1000:A:5 \
		--hold 1200:DOWN:5 \
		--hold 1400:A:5 \
		--probe "gTestMenuProbe+0x05:8" \
		--probe "gTestMenuProbe+0x0A:16" \
		--probe "gTestMenuProbe+0x0C:32" \
		--probe "gTestMenuProbe+0x10:32" \
		--probe "gTestMenuProbe+0x14:32" \
		--probe "gTestMenuProbe+0x18:32" \
		--probe "gTestMenuProbe+0x07:8" \
		--stats 25000 \
		--out "$OUT" >"$log_battle" 2>&1

	assert_completed "$log_battle" "Combat Art → Battle Test 流程无崩溃"

	state=$(probe_n_at "$log_battle" 25000 1)
	flags=$(probe_n_at "$log_battle" 25000 2)
	v0=$(probe_n_at "$log_battle" 25000 3)
	v1=$(probe_n_at "$log_battle" 25000 4)
	v2=$(probe_n_at "$log_battle" 25000 5)
	v3=$(probe_n_at "$log_battle" 25000 6)
	case_id=$(probe_n_at "$log_battle" 25000 7)

	if [ "$state" = "3" ] && [ "$flags" = "8191" ] && [ "$v2" = "43" ] &&
	   [ "$v3" = "8191" ] && [ "$case_id" = "15" ] &&
	   [ -n "$v0" ] && [ "$v0" -gt 0 ] && [ -n "$v1" ] && [ "$v1" -gt 0 ]; then
		ok "Combat Art 真实战斗通过（state=$state, checks=$flags, atk=$v0, plain=$v1, uses=$v2）"
	else
		bad "Combat Art 真实战斗失败（state=${state:-?}, checks=${flags:-?}, atk=${v0:-?}, plain=${v1:-?}, uses=${v2:-?}, bits=${v3:-?}, case=${case_id:-?}）"
	fi
}
