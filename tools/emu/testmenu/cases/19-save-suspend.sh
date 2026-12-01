#!/usr/bin/env bash
# 19: save -> suspend: write a suspend save, invalidate it, read it back.

case_19_save_suspend() {
	local log="$OUT/19-save-suspend.log"
	local save_file="$OUT/19-save.sav"
	local state case_id flags valid turn
	local save_bytes

	echo "== 19 testmenu: 顶层 → Test → Save → Suspend"

	# Save 菜单第 5 项（Write + Load / Write / Load / Corrupt / Suspend）
	"$RUN" "$ROM" --quiet --frames 6000 \
		--sym "$SYM" \
		--hold 300:DOWN:5 \
		--hold 400:A:5 \
		--hold 500:DOWN:5 \
		--hold 600:A:5 \
		--hold 700:DOWN:5 \
		--hold 750:DOWN:5 \
		--hold 800:DOWN:5 \
		--hold 850:DOWN:5 \
		--hold 900:A:5 \
		--probe "gTestMenuProbe+0x05:8" \
		--probe "gTestMenuProbe+0x07:8" \
		--probe "gTestMenuProbe+0x0A:16" \
		--probe "gTestMenuProbe+0x0C:32" \
		--probe "gTestMenuProbe+0x10:32" \
		--stats 5600 \
		--save-out "$save_file" \
		--out "$OUT" >"$log" 2>&1

	assert_completed "$log" "Suspend 写读无崩溃"

	state=$(probe_n_at "$log" 5600 1)
	case_id=$(probe_n_at "$log" 5600 2)
	flags=$(probe_n_at "$log" 5600 3)
	valid=$(probe_n_at "$log" 5600 4)
	turn=$(probe_n_at "$log" 5600 5)
	save_bytes=$(stat -c %s "$save_file" 2>/dev/null || echo 0)

	if [ "$state" = "3" ] && [ "$case_id" = "9" ] && [ "$flags" = "0" ] &&
	   [ "$valid" = "1" ] && [ "$turn" = "7" ] && [ "$save_bytes" -gt 0 ]; then
		ok "Suspend 写读正确（valid=$valid, turn=$turn, sram=$save_bytes）"
	else
		bad "Suspend 写读状态不对（state=${state:-?}, case=${case_id:-?}, flags=${flags:-?}, valid=${valid:-?}, turn=${turn:-?}, sram=${save_bytes:-?}）"
	fi
}
