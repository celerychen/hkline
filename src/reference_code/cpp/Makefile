CXX ?= g++
CXXFLAGS = -std=c++17 -O2 -Iinclude

# 20 个指标：19 个界面指标 + ATR 基础模块（CHAN 缠论不纳入 C++ 范围）
INDICATORS = ATR MA EMA IIR ONE_EURO JMA MACD MA_SLOPE RSI BOLL KDJ VOL \
             RSRS YZ_VOLATILITY CHOP DMX DONCHIAN MA_INVERSE ZIGZAG SUPERTREND

# 全部模块源 -> 目标文件（指标间有依赖，如 SUPERTREND->ATR、MA_INVERSE->JMA，统一先编后链）
SRCS = $(wildcard src/*.cpp)
OBJS = $(patsubst src/%.cpp,bin/obj/%.o,$(SRCS))

.PHONY: all-tests clean objs runner run-all $(INDICATORS)

# 全部指标跑一遍（走统一列式接口）
all-tests: runner
	@mkdir -p out
	@for n in $(INDICATORS); do ./bin/fiv_ts_run $$n data/sample.csv out/$$n.csv >/dev/null || exit 1; done
	@echo "all-tests: 已生成 $$(ls out | wc -l | tr -d ' ') 个输出 -> out/"

objs: $(OBJS)

bin/obj/%.o: src/%.cpp
	@mkdir -p bin/obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

runner: bin/fiv_ts_run
bin/fiv_ts_run: tests/fiv_ts_run.cpp objs
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) tests/fiv_ts_run.cpp $(OBJS) -o bin/fiv_ts_run

# 单独验证某一个指标：make MA  ->  out/MA.csv
$(INDICATORS): runner
	@mkdir -p out
	./bin/fiv_ts_run $@ data/sample.csv out/$@.csv

run-all: all-tests

test-%: %
	@true

clean:
	rm -rf bin out
