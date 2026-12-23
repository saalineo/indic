CC     ?= gcc
CXX    ?= g++
FLAGS  = -Wall -Wextra -pedantic -O2
EXAMPLE_NAMES = init colors conditional_style terminal_width progress progress_string spinner_frames spinner cursor ascii_progress multi
EXAMPLE_BINS = $(addprefix example-,$(EXAMPLE_NAMES))

all: demo test

demo: examples/demo.c indic.h
	$(CC) -std=c99 $(FLAGS) examples/demo.c -o demo

examples: $(EXAMPLE_BINS)

example-multi: examples/multi.c indic.h
	$(CC) -std=c99 $(FLAGS) -pthread $< -o $@

example-%: examples/%.c indic.h
	$(CC) -std=c99 $(FLAGS) $< -o $@

test: tests/test.c tests/context.c tests/progress_update.c tests/terminal_config.c tests/force_tty.c tests/force_color.c tests/runtime_flags.c tests/signal_cleanup.c tests/multi.c tests/styles.c tests/spinner.c tests/cli_ui.c tests/cpp_raii.cpp indic.h
	$(CC) -std=c99 $(FLAGS) tests/test.c -o test_c
	$(CXX) -x c++ $(FLAGS) tests/test.c -o test_cpp
	$(CC) -std=c99 $(FLAGS) tests/multifile_main.c tests/multifile_worker.c -o test_multifile_c
	$(CXX) -x c++ $(FLAGS) tests/multifile_main.c tests/multifile_worker.c -o test_multifile_cpp
	$(CC) -std=c99 $(FLAGS) tests/terminal_config.c -o test_terminal_config_c
	$(CXX) -x c++ $(FLAGS) tests/terminal_config.c -o test_terminal_config_cpp
	$(CC) -std=c99 $(FLAGS) tests/force_tty.c -o test_force_tty_c
	$(CXX) -x c++ $(FLAGS) tests/force_tty.c -o test_force_tty_cpp
	$(CC) -std=c99 $(FLAGS) tests/force_color.c -o test_force_color_c
	$(CXX) -x c++ $(FLAGS) tests/force_color.c -o test_force_color_cpp
	$(CC) -std=c99 $(FLAGS) tests/progress_update.c -o test_progress_update_c
	$(CXX) -x c++ $(FLAGS) tests/progress_update.c -o test_progress_update_cpp
	$(CC) -std=c99 $(FLAGS) tests/runtime_flags.c -o test_runtime_flags_c
	$(CXX) -x c++ $(FLAGS) tests/runtime_flags.c -o test_runtime_flags_cpp
	$(CC) -std=c99 $(FLAGS) tests/signal_cleanup.c -o test_signal_cleanup_c
	$(CXX) -x c++ $(FLAGS) tests/signal_cleanup.c -o test_signal_cleanup_cpp
	$(CC) -std=c99 $(FLAGS) -pthread tests/context.c -o test_context_c
	$(CC) -std=c99 $(FLAGS) -pthread tests/multi.c -o test_multi_c
	$(CXX) -x c++ $(FLAGS) -pthread tests/multi.c -o test_multi_cpp
	$(CC) -std=c99 $(FLAGS) tests/styles.c -o test_styles_c
	$(CXX) -x c++ $(FLAGS) tests/styles.c -o test_styles_cpp
	$(CC) -std=c99 $(FLAGS) tests/spinner.c -o test_spinner_c
	$(CXX) -x c++ $(FLAGS) tests/spinner.c -o test_spinner_cpp
	$(CC) -std=c99 $(FLAGS) tests/cli_ui.c -o test_cli_ui_c
	$(CXX) -x c++ $(FLAGS) tests/cli_ui.c -o test_cli_ui_cpp
	$(CXX) $(FLAGS) tests/cpp_raii.cpp -o test_cpp_raii
	./test_c
	./test_cpp
	./test_multifile_c
	./test_multifile_cpp
	./test_terminal_config_c
	./test_terminal_config_cpp
	./test_force_tty_c
	./test_force_tty_cpp
	./test_force_color_c
	./test_force_color_cpp
	./test_progress_update_c
	./test_progress_update_cpp
	./test_runtime_flags_c
	./test_runtime_flags_cpp
	./test_signal_cleanup_c
	./test_signal_cleanup_cpp
	./test_context_c
	./test_multi_c
	./test_multi_cpp
	./test_styles_c
	./test_styles_cpp
	./test_spinner_c
	./test_spinner_cpp
	./test_cli_ui_c
	./test_cli_ui_cpp
	./test_cpp_raii

WINCC  ?= x86_64-w64-mingw32-gcc
WINCXX ?= x86_64-w64-mingw32-g++

win:
	$(WINCC) -std=c99 $(FLAGS) examples/demo.c -o demo.exe
	$(WINCC) -std=c99 $(FLAGS) tests/test.c -o test.exe
	$(WINCXX) -x c++ $(FLAGS) tests/test.c -o test_cpp.exe
	$(WINCC) -std=c99 $(FLAGS) tests/multifile_main.c tests/multifile_worker.c -o test_multifile.exe
	$(WINCXX) -x c++ $(FLAGS) tests/multifile_main.c tests/multifile_worker.c -o test_multifile_cpp.exe

clean:
	rm -f demo $(EXAMPLE_BINS) test_c test_cpp test_multifile_c test_multifile_cpp test_terminal_config_c test_terminal_config_cpp test_force_tty_c test_force_tty_cpp test_force_color_c test_force_color_cpp test_progress_update_c test_progress_update_cpp test_runtime_flags_c test_runtime_flags_cpp test_signal_cleanup_c test_signal_cleanup_cpp test_context_c test_multi_c test_multi_cpp test_styles_c test_styles_cpp test_spinner_c test_spinner_cpp test_cli_ui_c test_cli_ui_cpp test_cpp_raii demo.exe test.exe test_cpp.exe test_multifile.exe test_multifile_cpp.exe

.PHONY: all examples test win clean
