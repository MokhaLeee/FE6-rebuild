#!/usr/bin/env bash
# 22: Test → Combat → Solo Anim: the standalone solo battle-animation screen.
#
# The screen is normally opened from 設定 → 戦闘アニメ = ソロ; the case's turn-1
# event opens it directly, so this script only drives the roster keys.  The
# screen is UI, so the assertions come from gSoloAnimProbe after each press.

case_22_solo_anim() {
	local log="$OUT/22-solo-anim.log"
	local count unit row state value active

	echo "== 22 testmenu: Test → Combat → Solo Anim（技能：A/←/→ 循环、↓ 移动/滚动、B 退出）"

	# 顶层：Start Game -> Test（DOWN, A）
	# TestRoot：Game -> Save -> Test Chapter -> Combat（DOWN x3, A）
	# Combat：Combat Art -> Solo Anim（DOWN, A）；章节 turn-1 事件打开画面
	# --probe 顺序：1 count, 2 cursor_unit, 3 cursor_row, 4 state,
	#               5 value(UNIT_FLAG_SOLOANIM), 6 active
	"$RUN" "$ROM" --quiet --frames 9000 \
		--sym "$SYM" \
		--hold 300:DOWN:5 \
		--hold 400:A:5 \
		--hold 500:DOWN:5 \
		--hold 600:DOWN:5 \
		--hold 700:DOWN:5 \
		--hold 800:A:5 \
		--hold 900:DOWN:5 \
		--hold 1000:A:5 \
		--hold 2500:A:5 \
		--hold 3000:A:5 \
		--hold 3500:A:5 \
		--hold 4000:LEFT:5 \
		--hold 4500:RIGHT:5 \
		--hold 5000:DOWN:5 \
		--hold 5500:B:5 \
		--probe "gSoloAnimProbe+0x00:8" \
		--probe "gSoloAnimProbe+0x01:8" \
		--probe "gSoloAnimProbe+0x02:8" \
		--probe "gSoloAnimProbe+0x03:8" \
		--probe "gSoloAnimProbe+0x04:16" \
		--probe "gSoloAnimProbe+0x06:8" \
		--stats 2400 \
		--stats 2900 \
		--stats 3400 \
		--stats 3900 \
		--stats 4400 \
		--stats 4900 \
		--stats 5400 \
		--stats 6000 \
		--out "$OUT" >"$log" 2>&1

	assert_completed "$log" "Solo Anim 画面无崩溃"

	count=$(probe_n_at "$log" 2400 1)
	unit=$(probe_n_at "$log" 2400 2)
	row=$(probe_n_at "$log" 2400 3)
	state=$(probe_n_at "$log" 2400 4)
	value=$(probe_n_at "$log" 2400 5)
	active=$(probe_n_at "$log" 2400 6)

	if [ "$count" = "16" ] && [ "$unit" = "0" ] && [ "$row" = "0" ] &&
	   [ "$state" = "0" ] && [ "$value" = "0" ] && [ "$active" = "1" ]; then
		ok "Solo Anim 打开（units=$count, cursor=$unit, state=$state, anim=$value）"
	else
		bad "Solo Anim 打开失败（units=${count:-?}, cursor=${unit:-?}, row=${row:-?}, state=${state:-?}, anim=${value:-?}, active=${active:-?}）"
	fi

	# A：0 -> 1 (0x4000) -> 2 (0x8000) -> 0
	value=$(probe_n_at "$log" 2900 5)
	if [ "$value" = "16384" ]; then
		ok "A 第一下：オフ -> １（$value）"
	else
		bad "A 第一下没有把 アニメ 设成 １（value=${value:-?}）"
	fi

	value=$(probe_n_at "$log" 3400 5)
	if [ "$value" = "32768" ]; then
		ok "A 第二下：１ -> ２（$value）"
	else
		bad "A 第二下没有把 アニメ 设成 ２（value=${value:-?}）"
	fi

	value=$(probe_n_at "$log" 3900 5)
	if [ "$value" = "0" ]; then
		ok "A 第三下：２ -> オフ（$value）"
	else
		bad "A 第三下没有回到 オフ（value=${value:-?}）"
	fi

	# ← 从 0 往下循环到 2，→ 再回到 0
	value=$(probe_n_at "$log" 4400 5)
	if [ "$value" = "32768" ]; then
		ok "←：オフ -> ２（反向循环，$value）"
	else
		bad "← 反向循环不对（value=${value:-?}）"
	fi

	value=$(probe_n_at "$log" 4900 5)
	if [ "$value" = "0" ]; then
		ok "→：２ -> オフ（$value）"
	else
		bad "→ 循环不对（value=${value:-?}）"
	fi

	# ↓ 移动光标；B 退出后 active 清 0
	unit=$(probe_n_at "$log" 5400 2)
	row=$(probe_n_at "$log" 5400 3)
	if [ "$unit" = "1" ] && [ "$row" = "1" ]; then
		ok "↓：光标移到第 2 行（unit=$unit, row=$row）"
	else
		bad "↓ 没有移动光标（unit=${unit:-?}, row=${row:-?}）"
	fi

	active=$(probe_n_at "$log" 6000 6)
	if [ "$active" = "0" ]; then
		ok "B 退出后画面已关闭（active=0）"
	else
		bad "B 退出后画面仍在（active=${active:-?}）"
	fi

	# 第二个进程：连按 6 次 ↓，光标应停在可见区底部并开始滚动
	log="$OUT/22-solo-anim-scroll.log"

	"$RUN" "$ROM" --quiet --frames 8000 \
		--sym "$SYM" \
		--hold 300:DOWN:5 \
		--hold 400:A:5 \
		--hold 500:DOWN:5 \
		--hold 600:DOWN:5 \
		--hold 700:DOWN:5 \
		--hold 800:A:5 \
		--hold 900:DOWN:5 \
		--hold 1000:A:5 \
		--hold 2400:DOWN:5 \
		--hold 2700:DOWN:5 \
		--hold 3000:DOWN:5 \
		--hold 3300:DOWN:5 \
		--hold 3600:DOWN:5 \
		--hold 3900:DOWN:5 \
		--probe "gSoloAnimProbe+0x00:8" \
		--probe "gSoloAnimProbe+0x01:8" \
		--probe "gSoloAnimProbe+0x02:8" \
		--probe "gSoloAnimProbe+0x03:8" \
		--stats 4300 \
		--out "$OUT" >"$log" 2>&1

	assert_completed "$log" "Solo Anim 滚动无崩溃"

	count=$(probe_n_at "$log" 4300 1)
	unit=$(probe_n_at "$log" 4300 2)
	row=$(probe_n_at "$log" 4300 3)
	state=$(probe_n_at "$log" 4300 4)

	if [ "$count" = "16" ] && [ "$unit" = "6" ] && [ "$row" = "4" ] && [ "$state" = "0" ]; then
		ok "↓ x6：光标停在底部并滚动列表（unit=$unit, row=$row, state=$state）"
	else
		bad "列表滚动不对（units=${count:-?}, unit=${unit:-?}, row=${row:-?}, state=${state:-?}）"
	fi
}
