#!/usr/bin/env bash
# prep 界面回归：录制基线 / 逐帧对比当前 ROM。
#
#   ./tools/emu/prep-regress.sh list                 # 列出场景
#   ./tools/emu/prep-regress.sh record               # 用当前 ROM 写 golden
#   ./tools/emu/prep-regress.sh check                # 当前 ROM 对比 golden
#   ./tools/emu/prep-regress.sh check --scenario S05 # 只跑一个场景
#   ./tools/emu/prep-regress.sh dump --scenario S05 --frame 10600
#                                                   # GDB 导出 VRAM/pal/OAM
#   ./tools/emu/prep-regress.sh suite-record        # 记录 testmenu 失败集
#   ./tools/emu/prep-regress.sh suite-check         # 对比 testmenu 失败集
#   ./tools/emu/prep-regress.sh report              # golden 截图汇总（.build/prep-report）
#
# 判据与阈值见 docs/develop-notes/prepscreen-refactor-plan.md §5：
#   probes  逐值相同（模型状态，最重要）
#   hashes  逐帧画面哈希；P1/P2 要求 budget 0，动画拆子 proc 后用 --shift 2
#   shots   静止帧逐像素相同
#
# golden 落在 tools/emu/.build/prep-golden/（.build 被 gitignore）。
set -uo pipefail

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)

BUILD="$HERE/.build"
RUN="$BUILD/gbarun"
CMP="$HERE/prep_regress_cmp.py"
GOLDEN=${GOLDEN:-$BUILD/prep-golden}
TMP=${TMP:-$BUILD/prep-regress}
ROM=${ROM:-$ROOT/fe6re.gba}
SYM=${SYM:-$ROOT/fe6re.sym}
ELF=${ELF:-$ROOT/fe6re.elf}
GDB=${GDB:-/opt/devkitpro/devkitARM/bin/arm-none-eabi-gdb}
SHIFT_BUDGET=${SHIFT_BUDGET:-0}

# 公共前缀：开机 → Test → Prep，准备画面 10000 帧就绪（与现有 case 一致）
PREFIX=(
	--hold 300:DOWN:5
	--hold 400:A:5
	--hold 500:DOWN:5
	--hold 600:DOWN:5
	--hold 700:A:5
	--press-when "gPlaySt+0xE:8:=46,gPrepMenuItemCnt:8:=0;A;3;30"
)

# gPrepProbe 5 个 u32（0x00..0x13）+ 几个全局（gbarun 上限 16 个 --probe）
PROBES=(
	--probe "gPrepProbe+0x00:32"
	--probe "gPrepProbe+0x04:32"
	--probe "gPrepProbe+0x08:32"
	--probe "gPrepProbe+0x0C:32"
	--probe "gPrepProbe+0x10:32"
	--probe "gPlaySt+0x14:8"
	--probe "gBmSt+0x4:8"
	--probe "gPrepMenuItemCnt:8"
	--probe "gPrepUnitCount:8"
)

ALL_SCENARIOS=(S01 S02 S03 S04 S05 S06 S07 S08 S09 S10 S11 S12 S13 S14 S15 S16 S17)

# ---------------------------------------------------------------- 场景定义
# 每个场景：FRAMES / DESC / EXTRA（10000 帧之后的操作与观测帧）
scenario_setup() {
	FRAMES=0
	DESC=""
	PREFIX_OVERRIDE=()
	EXTRA=()
	STATS=()
	SHOTS=()
	IGNORE=""

	case "$1" in
	S01)
		DESC="主菜单静止（准备画面就绪）"
		FRAMES=13000
		STATS=(10200 11000 12000)
		SHOTS=(12000)
		;;
	S02)
		DESC="主菜单上下移动 + 首尾环绕"
		FRAMES=14000
		EXTRA=(
			--hold 10000:DOWN:5 --hold 10300:DOWN:5
			--hold 10600:DOWN:5 --hold 10900:DOWN:5
			--hold 11200:UP:5 --hold 11500:UP:5
			--hold 11800:UP:5 --hold 12100:UP:5
			--hold 12400:UP:5
		)
		STATS=(10100 10500 11000 11300 12200 12800)
		SHOTS=(12800)
		;;
	S03)
		DESC="菜单项帮助框（R 开 / 跟光标 / B 关）"
		FRAMES=12000
		EXTRA=(
			--hold 10000:R:5 --hold 10400:DOWN:5 --hold 10800:B:5
		)
		STATS=(10200 10600 11000 11400)
		SHOTS=(11400)
		;;
	S04)
		DESC="B 取消准备画面（label 6 → 退出）"
		FRAMES=15000
		EXTRA=(--hold 10000:B:5)
		STATS=(11000 13000 14500)
		SHOTS=(13000)
		;;
	S05)
		DESC="人物选择：A 进入 / B 返回（折叠动画）"
		FRAMES=15000
		EXTRA=(--hold 10000:A:5 --hold 11000:B:5)
		STATS=(10400 10800 11400 11800 13000)
		SHOTS=(10600 13000)
		;;
	S06)
		DESC="人物选择：A 切换部署（非强制单位，进出各一次）"
		FRAMES=15000
		EXTRA=(
			--hold 10000:A:5 --hold 11000:DOWN:5
			--hold 11500:A:5 --hold 12300:A:5
		)
		STATS=(10800 11800 12700 14000)
		SHOTS=(11800 12700)
		;;
	S07)
		DESC="人物选择：START 开战（60 帧闪烁 → 地图）"
		FRAMES=16000
		EXTRA=(--hold 10000:A:5 --hold 11000:START:5)
		STATS=(10600 11200 13000 15000)
		SHOTS=(15000)
		;;
	S08)
		DESC="二级菜单（アイテム整理）：进入 / 移动 / 取消回人物选择"
		FRAMES=15000
		EXTRA=(
			--hold 10000:DOWN:5 --hold 10300:A:5
			--hold 11200:A:5 --hold 11800:DOWN:5
			--hold 12200:UP:5 --hold 12600:B:5
		)
		STATS=(10400 11500 12000 12400 13400)
		SHOTS=(11500 13400)
		;;
	S09)
		DESC="交易：选人 → 选物品 → 换到对侧 → 交换 → 返回"
		FRAMES=22000
		EXTRA=(
			--hold 10000:DOWN:5 --hold 10300:A:5
			--hold 11200:A:5 --hold 11800:A:5
			--hold 12600:DOWN:5 --hold 13200:A:5
			--hold 14400:A:5 --hold 15000:UP:5
			--hold 15600:A:5 --hold 16800:B:5
			--hold 17800:B:5
		)
		STATS=(13600 14600 15300 16100 17200 18400)
		SHOTS=(13600 16100 18400)
		;;
	S10)
		DESC="输送队：あずける / うけとる / 翻页 / 退出"
		FRAMES=24000
		EXTRA=(
			--hold 10000:DOWN:5 --hold 10300:A:5
			--hold 11200:A:5 --hold 11800:DOWN:5
			--hold 12200:DOWN:5 --hold 12800:A:5
			--hold 13600:A:5 --hold 14200:A:5
			--hold 15000:DOWN:5 --hold 15600:A:5
			--hold 16400:RIGHT:5 --hold 17200:LEFT:5
			--hold 18000:A:5 --hold 19400:B:5
		)
		STATS=(13400 14100 15400 16000 16440 16700 16900 17600 17800 18600 20000)
		SHOTS=(14100 16000 17000 18600)
		# item list animations run in child procs: the frames inside the flip
		# windows may differ by one frame, everything outside must match exactly
		IGNORE="16395-16420,17195-17220"
		;;
	S11)
		DESC="全物品：移动 / 翻页 / 返回"
		FRAMES=20000
		EXTRA=(
			--hold 10000:DOWN:5 --hold 10300:A:5
			--hold 11200:A:5 --hold 11800:DOWN:5
			--hold 12200:DOWN:5 --hold 12600:DOWN:5
			--hold 13200:A:5 --hold 14000:DOWN:5
			--hold 14400:RIGHT:5 --hold 15200:LEFT:5
			--hold 16200:B:5
		)
		STATS=(13800 14600 15400 16400 17600)
		SHOTS=(14600 17600)
		IGNORE="14395-14420,15195-15220"
		;;
	S12)
		DESC="舍弃：确认框 No 取消 → 重开 → Yes 丢弃"
		FRAMES=20000
		EXTRA=(
			--hold 10000:DOWN:5 --hold 10300:A:5
			--hold 11200:A:5 --hold 11800:DOWN:5
			--hold 12400:A:5 --hold 13200:A:5
			--hold 13900:A:5 --hold 14800:A:5
			--hold 15400:LEFT:5 --hold 16000:A:5
			--hold 17400:B:5
		)
		STATS=(13000 13400 14200 14900 15800 16600 17800)
		SHOTS=(13400 15000 16600 17800)
		;;
	S13)
		DESC="記録する / マップを見る（返回路径）"
		FRAMES=17000
		EXTRA=(
			--hold 10000:DOWN:5 --hold 10200:DOWN:5
			--hold 10500:A:5 --hold 12000:B:5
			--hold 12500:DOWN:5 --hold 12700:A:5
		)
		STATS=(11000 13500)
		SHOTS=(11000 13500)
		;;
	S14)
		DESC="人物选择 → R → 状态画面往返"
		FRAMES=15000
		EXTRA=(--hold 10000:A:5 --hold 11000:R:5)
		STATS=(11200 12500 14000)
		SHOTS=(12500)
		;;
	S15)
		DESC="主菜单 START 直接开战"
		FRAMES=15000
		EXTRA=(--hold 10000:START:5)
		STATS=(10200 11500 14000)
		SHOTS=(14000)
		;;
	S16)
		# the map supply screen is opened by the chapter's turn-1 event, so
		# this scenario boots CHAPTER_TEST straight from the test menu
		DESC="地图内输送队（章节 turn-1 事件直接打开）"
		FRAMES=14000
		PREFIX_OVERRIDE=(
			--hold 300:DOWN:5 --hold 400:A:5
			--hold 500:DOWN:5 --hold 600:DOWN:5 --hold 700:DOWN:5
			--hold 800:DOWN:5 --hold 900:DOWN:5 --hold 1000:DOWN:5
			--hold 1100:A:5
		)
		STATS=(2000 3000 5000 8000 12000)
		SHOTS=(5000 12000)
		;;
	S17)
		# "Test Prep+" entry: 16 units, more rows than the 14-row window
		DESC="人物选择：16 单位列表滚动"
		FRAMES=18000
		PREFIX_OVERRIDE=(
			--hold 300:DOWN:5 --hold 400:A:5
			--hold 500:DOWN:5 --hold 600:DOWN:5 --hold 700:DOWN:5
			--hold 800:DOWN:5 --hold 900:DOWN:5 --hold 1000:DOWN:5
			--hold 1100:DOWN:5 --hold 1200:A:5
		)
		EXTRA=(
			--hold 10000:A:5
			--hold 11000:DOWN:5 --hold 11200:DOWN:5 --hold 11400:DOWN:5
			--hold 11600:DOWN:5 --hold 11800:DOWN:5 --hold 12000:DOWN:5
			--hold 12200:DOWN:5 --hold 12400:DOWN:5
			--hold 14000:UP:5 --hold 14200:UP:5 --hold 14400:UP:5
		)
		STATS=(10200 10500 11000 11500 12000 12500 13000 14500 15000)
		SHOTS=(13000 15000)
		;;
	*)
		echo "prep-regress: 未知场景 '$1'（用 list 查看）" >&2
		return 1
		;;
	esac
}

# ---------------------------------------------------------------- 执行
run_one() {
	local id=$1
	local out=$2
	local stats=() shots=() probes=() f

	mkdir -p "$out"

	scenario_setup "$id" || return 1

	for f in "${STATS[@]}"; do stats+=(--stats "$f"); done
	for f in "${SHOTS[@]}"; do shots+=(--shot "$f"); done
	[ "$RUN_PROBES" = "1" ] && probes=("${PROBES[@]}")

	local prefix=("${PREFIX[@]}")
	[ ${#PREFIX_OVERRIDE[@]} -gt 0 ] && prefix=("${PREFIX_OVERRIDE[@]}")

	"$RUN" "$ROM" --quiet --frames "$FRAMES" --sym "$SYM" \
		"${prefix[@]}" "${EXTRA[@]}" "${probes[@]}" \
		--hash-every 1 "${stats[@]}" "${shots[@]}" \
		--out "$out" >"$out/run.log" 2>&1

	grep '^HASH ' "$out/run.log" >"$out/hashes.txt" || true
	grep '^PROBE ' "$out/run.log" >"$out/probes.txt" || true

	if grep -q '^CRASH' "$out/run.log"; then
		echo "  CRASH: $(grep -m1 '^CRASH' "$out/run.log")" >&2
		return 1
	fi
	if ! grep -q '^DONE' "$out/run.log"; then
		echo "  未跑完: $(tail -1 "$out/run.log")" >&2
		return 1
	fi
	return 0
}

sha() {
	sha256sum "$1" 2>/dev/null | cut -d' ' -f1
}

scenario_line() {
	local id=$1
	scenario_setup "$id" >/dev/null 2>&1 || return 0
	printf '%-4s %s\n' "$id" "$DESC"
}

cmd_list() {
	echo "可用场景："
	local id
	for id in "${ALL_SCENARIOS[@]}"; do
		scenario_line "$id"
	done
}

# 解析 [--scenario ID]... [--shift N] [--skip-probes]，默认全部场景
RUN_PROBES=1
parse_common() {
	IDS=()
	BUDGET=$SHIFT_BUDGET
	while [ $# -gt 0 ]; do
		case "$1" in
		--scenario) IDS+=("$2"); shift 2 ;;
		--shift) BUDGET=$2; shift 2 ;;
		--skip-probes) RUN_PROBES=0; shift ;;
		*) IDS+=("$1"); shift ;;
		esac
	done
	[ ${#IDS[@]} -eq 0 ] && IDS=("${ALL_SCENARIOS[@]}")
}

cmd_record() {
	local id fail=0
	parse_common "$@"

	if [ ${#IDS[@]} -eq ${#ALL_SCENARIOS[@]} ]; then
		rm -rf "$GOLDEN"
	fi
	mkdir -p "$GOLDEN"

	if [ ! -f "$GOLDEN/meta.txt" ]; then
		{
			echo "date $(date -Iseconds)"
			echo "git $(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo unknown)"
			echo "rom $(sha "$ROM")"
			echo "sym $(sha "$SYM")"
			echo "gbarun $(sha "$RUN")"
		} >"$GOLDEN/meta.txt"
	fi

	echo "== record: $(basename "$ROM") → $GOLDEN"
	for id in "${IDS[@]}"; do
		printf '  %-4s ' "$id"
		if run_one "$id" "$GOLDEN/$id"; then
			printf 'ok (%s 帧, %s 观测帧)\n' \
				"$(grep -c '^HASH ' "$GOLDEN/$id/hashes.txt")" \
				"$(grep -c '^PROBE ' "$GOLDEN/$id/probes.txt")"
		else
			printf 'FAILED\n'
			fail=1
		fi
	done

	echo "== 截图索引：./tools/emu/prep-regress.sh report"
	echo "== 录完；最后一条 probe 供人工确认："
	for id in "${IDS[@]}"; do
		[ -f "$GOLDEN/$id/probes.txt" ] || continue
		printf '  %-4s %s\n' "$id" "$(tail -1 "$GOLDEN/$id/probes.txt")"
	done
	return $fail
}

cmd_check() {
	local ids id budget line
	parse_common "$@"
	ids=("${IDS[@]}")
	budget=$BUDGET

	if [ ! -d "$GOLDEN" ]; then
		echo "prep-regress: 没有 golden（先跑 record）" >&2
		return 2
	fi

	echo "== check: $(basename "$ROM") vs golden（shift budget=$budget）"
	local fail=0 npass=0 nfail=0

	for id in "${ids[@]}"; do
		scenario_setup "$id" >/dev/null 2>&1 || { echo "  跳过未知场景 $id"; continue; }
		printf '  %-4s %-32s' "$id" "$DESC"

		if [ ! -d "$GOLDEN/$id" ]; then
			printf ' NO-GOLDEN\n'
			nfail=$((nfail + 1))
			fail=1
			continue
		fi

		if ! run_one "$id" "$TMP/$id"; then
			printf ' RUN-FAIL\n'
			nfail=$((nfail + 1))
			fail=1
			continue
		fi

		local ok=1 detail=""
		if [ "$RUN_PROBES" = "1" ] && ! line=$(python3 "$CMP" probes "$GOLDEN/$id/probes.txt" "$TMP/$id/probes.txt" "$IGNORE"); then
			ok=0
			detail+=" probes: $(echo "$line" | head -1);"
		fi
		if ! line=$(python3 "$CMP" hashes "$GOLDEN/$id/hashes.txt" "$TMP/$id/hashes.txt" "$budget" "$IGNORE"); then
			ok=0
			detail+=" hash: $(echo "$line" | head -1);"
		fi
		for f in $(scenario_shots); do
			local g="$GOLDEN/$id/$(printf 'frame_%05u.png' "$f")"
			local n="$TMP/$id/$(printf 'frame_%05u.png' "$f")"
			[ -f "$g" ] || continue
			if ! line=$(python3 "$CMP" shot "$g" "$n"); then
				ok=0
				detail+=" shot@$f: $(echo "$line" | head -1);"
			fi
		done

		if [ $ok -eq 1 ]; then
			printf ' PASS\n'
			npass=$((npass + 1))
		else
			printf ' FAIL%s\n' "$detail"
			nfail=$((nfail + 1))
			fail=1
		fi
	done

	echo "== 结果：$npass 通过，$nfail 失败"
	return $fail
}

scenario_shots() {
	local f
	for f in "${SHOTS[@]}"; do echo "$f"; done
}

cmd_dump() {
	local id="" frame="" out=""
	while [ $# -gt 0 ]; do
		case "$1" in
		--scenario) id=$2; shift 2 ;;
		--frame) frame=$2; shift 2 ;;
		--out) out=$2; shift 2 ;;
		*) echo "dump: 未知参数 $1" >&2; return 2 ;;
		esac
	done
	[ -n "$id" ] && [ -n "$frame" ] || { echo "用法: dump --scenario S05 --frame 10600 [--out DIR]" >&2; return 2; }
	scenario_setup "$id" >/dev/null 2>&1 || return 2
	out=${out:-$TMP/dump-$id-$frame}
	mkdir -p "$out"

	"$RUN" "$ROM" --quiet --frames "$((frame + 60))" --sym "$SYM" \
		"${PREFIX[@]}" "${EXTRA[@]}" --gdb-at "$frame" \
		--out "$out" >"$out/gdb.log" 2>&1 &
	local pid=$!

	local i
	for i in $(seq 1 200); do
		grep -q 'GDB stub listening' "$out/gdb.log" && break
		sleep 0.1
	done
	if ! grep -q 'GDB stub listening' "$out/gdb.log"; then
		kill "$pid" 2>/dev/null
		echo "dump: gbarun 没有进入 GDB stub" >&2
		return 1
	fi

	"$GDB" -batch -ex "set complaints 0" \
		-ex "target remote 127.0.0.1:2345" \
		-ex "dump binary memory $out/vram.bin 0x06000000 0x06018000" \
		-ex "dump binary memory $out/pal.bin 0x05000000 0x05000400" \
		-ex "dump binary memory $out/oam.bin 0x07000000 0x07000400" \
		"$ELF" >"$out/gdb.out" 2>&1
	kill "$pid" 2>/dev/null
	wait "$pid" 2>/dev/null

	echo "dump: $out/{vram,pal,oam}.bin"
	return 0
}

suite_failset() {
	# 从 testmenu-tests.sh 的日志里提取失败项（去掉 ANSI 颜色）
	sed -r 's/\x1b\[[0-9;]*m//g' "$1" | sed -n 's/^  FAIL //p' | sort
}

suite_summary() {
	sed -r 's/\x1b\[[0-9;]*m//g' "$1" | sed -n 's/^== 结果：//p' | head -1
}

cmd_suite_record() {
	mkdir -p "$GOLDEN"
	local log="$GOLDEN/testmenu-baseline.txt"
	echo "== suite-record: 跑全套 testmenu（基线失败集）"
	"$ROOT/tools/emu/testmenu-tests.sh" >"$log" 2>&1
	local rc=$?
	suite_failset "$log" >"$GOLDEN/testmenu-fail.txt"
	echo "  结果: $(suite_summary "$log")（runner exit=$rc）"
	echo "  失败项: $(wc -l <"$GOLDEN/testmenu-fail.txt")"
	sed 's/^/    /' "$GOLDEN/testmenu-fail.txt"
	return 0
}

cmd_suite_check() {
	mkdir -p "$TMP"
	[ -f "$GOLDEN/testmenu-fail.txt" ] || { echo "suite-check: 先跑 suite-record" >&2; return 2; }
	local log="$TMP/testmenu.log"
	echo "== suite-check: 对比基线失败集"
	"$ROOT/tools/emu/testmenu-tests.sh" >"$log" 2>&1
	local rc=$?
	suite_failset "$log" >"$TMP/testmenu-fail.txt"

	local new fixed
	new=$(comm -13 "$GOLDEN/testmenu-fail.txt" "$TMP/testmenu-fail.txt")
	fixed=$(comm -23 "$GOLDEN/testmenu-fail.txt" "$TMP/testmenu-fail.txt")

	echo "  结果: $(suite_summary "$log")（runner exit=$rc）"
	[ -n "$fixed" ] && { echo "  修复（信息）:"; echo "$fixed" | sed 's/^/    /'; }
	if [ -n "$new" ]; then
		echo "  新增失败:"
		echo "$new" | sed 's/^/    /'
		return 1
	fi
	echo "  无新增失败"
	return 0
}

cmd_show() {
	local id=${1:-}
	[ -n "$id" ] || { echo "用法: show --scenario S05（或 show S05）" >&2; return 2; }
	[ "$id" = "--scenario" ] && id=${2:-}
	[ -f "$GOLDEN/$id/probes.txt" ] || { echo "show: 没有 $GOLDEN/$id" >&2; return 2; }
	echo "== $id（golden: $GOLDEN/$id/probes.txt）"
	python3 "$CMP" decode "$GOLDEN/$id/probes.txt"
}

usage() {
	cat <<EOF
用法: $0 <命令> [选项]

命令:
  list                            列出场景
  record [--scenario ID]...       录制 golden（默认全部）
  check  [--scenario ID]... [--shift N] [--skip-probes]
                                  对比 golden（默认全部；N = 允许的重同步跳帧数；
                                  --skip-probes 用于探针关闭的 A/B 变体，只比画面与截图）
  show   --scenario ID            把 golden 的 gPrepProbe 拆成字段打印
  dump --scenario ID --frame N    用 GDB 导出该帧的 VRAM/pal/OAM
  suite-record                    记录 testmenu 全套的基线失败集
  suite-check                     对比 testmenu 失败集，新增失败即失败

环境变量: ROM SYM ELF GOLDEN TMP SHIFT_BUDGET
场景: ${ALL_SCENARIOS[*]}
EOF
}

main() {
	[ -x "$RUN" ] || { echo "先运行 ./tools/emu/build.sh" >&2; exit 1; }
	local cmd=${1:-}
	shift || true
	case "$cmd" in
	list) cmd_list ;;
	record) cmd_record "$@" ;;
	check) cmd_check "$@" ;;
	show) cmd_show "$@" ;;
	dump) cmd_dump "$@" ;;
	suite-record) cmd_suite_record ;;
	suite-check) cmd_suite_check ;;
	report) python3 "$HERE/prep-report.py" ;;
	-h | --help | "") usage ;;
	*) echo "未知命令 '$cmd'" >&2; usage >&2; exit 2 ;;
	esac
}

main "$@"
