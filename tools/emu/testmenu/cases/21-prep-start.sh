#!/usr/bin/env bash
# 21/21: prep menu START shortcut: from the prep menu, START starts the battle.
#
# Same route as case 09 (Test Chapter -> prep screen), but instead of walking
# the cursor down to "ゲームを始める" and pressing A, the script presses START
# while the cursor is still on the first item.  Both must end up on the map with
# the prep flags cleared.

case_21_prep_start() {
	local log="$OUT/21-prep-start.log"
	local play_flags bm_flags chapter prompt_colors after_colors

	echo "== 21 testmenu: Prep 主菜单 START 直接开战"

	# 顶层：Start Game -> Test；TestRoot：Game -> Test Chapter（DOWN x2, A）-> Prep（A）
	# 准备画面在 10000 帧前就绪（同 09）；10000 帧直接按 START，不再 DOWN x4 + A。
	# --probe 顺序：1 gPlaySt.flags, 2 gBmSt.flags, 3 gPlaySt.chapter
	"$RUN" "$ROM" --quiet --frames 18000 \
		--sym "$SYM" \
		--hold 300:DOWN:5 \
		--hold 400:A:5 \
		--hold 500:DOWN:5 \
		--hold 600:DOWN:5 \
		--hold 700:A:5 \
		--hold 800:A:5 \
		--press-when "gPlaySt+0xE:8:=46,gPrepMenuItemCnt:8:=0;A;3;30" \
		--hold 10000:START:5 \
		--probe "gPlaySt+0x14:8" \
		--probe "gBmSt+0x4:8" \
		--probe "gPlaySt+0xE:8" \
		--stats 10000 --stats 12000 --stats 14000 --stats 16000 \
		--shot 10000 \
		--out "$OUT" >"$log" 2>&1

	assert_completed "$log" "Prep START 流程无崩溃"

	play_flags=$(probe_n_at "$log" 14000 1)
	bm_flags=$(probe_n_at "$log" 14000 2)
	chapter=$(probe_n_at "$log" 14000 3)
	prompt_colors=$(colors_at "$log" 10000)
	after_colors=$(colors_at "$log" 14000)

	if [ "$play_flags" = "0" ] && [ -n "$bm_flags" ] &&
	   [ "$((bm_flags & 16))" = "0" ] && [ "$chapter" = "46" ] &&
	   [ -n "$prompt_colors" ] && [ "$prompt_colors" -ge 100 ] &&
	   [ -n "$after_colors" ] && [ "$after_colors" -ge 300 ]; then
		ok "Prep 主菜单 START 直接开战（PLAY_FLAG_PREP=0, BM_FLAG_PREP=0, chapter=$chapter）"
		ok "Prep 菜单截图已保存（shot 10000，人工确认 PRESS START 在右侧折叠）"
	else
		bad "Prep START 未直接开战（play_flags=${play_flags:-?}, bm_flags=${bm_flags:-?}, chapter=${chapter:-?}, colors=${prompt_colors:-?}/${after_colors:-?}）"
	fi
}
