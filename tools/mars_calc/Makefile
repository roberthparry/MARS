# Standalone calculator commands delegate to the root library/build graph.
ifeq ($(abspath $(firstword $(MAKEFILE_LIST))),$(abspath $(lastword $(MAKEFILE_LIST))))
.DEFAULT_GOAL := all
MARS_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
DEBUG ?= 0
.PHONY: all test run clean install-marscalc uninstall-marscalc
all:
	+$(MAKE) --no-print-directory -C "$(MARS_ROOT)" DEBUG=$(DEBUG) calculator
test:
	+$(MAKE) --no-print-directory -j1 -C "$(MARS_ROOT)" DEBUG=$(DEBUG) test_calculator
run:
	+$(MAKE) --no-print-directory -C "$(MARS_ROOT)" DEBUG=$(DEBUG) calculator-run
clean:
	+$(MAKE) --no-print-directory -C "$(MARS_ROOT)" clean-calculator
install-marscalc uninstall-marscalc:
	+$(MAKE) --no-print-directory -C "$(MARS_ROOT)" DEBUG=$(DEBUG) $@
else
CALC_BUILD_DIR := tools/mars_calc/build/$(notdir $(BUILD_DIR))
CALC_SANITIZER_FLAGS ?=
CALC_MEMORY_BUILD_DIR := tools/mars_calc/build/asan
CALC_MEMORY_FLAGS := -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined
CALC_MEMORY_FONTCONFIG_DEBUG ?=
CALC_BIN := $(CALC_BUILD_DIR)/marscalc
CALC_CORE_SRCS := tools/mars_calc/src/calc_angles.c tools/mars_calc/src/calc_annotations.c \
    tools/mars_calc/src/calc_catalog.c tools/mars_calc/src/calc_constants.c \
    tools/mars_calc/src/calc_engine.c \
    tools/mars_calc/src/calc_format.c tools/mars_calc/src/calc_key_families.c \
    tools/mars_calc/src/calc_keypad.c tools/mars_calc/src/calc_layout.c \
    tools/mars_calc/src/calc_math.c \
    tools/mars_calc/src/calc_operations.c \
    tools/mars_calc/src/calc_parse.c tools/mars_calc/src/calc_preferences.c \
    tools/mars_calc/src/calc_session.c tools/mars_calc/src/calc_storage.c \
    tools/mars_calc/src/calc_replay.c tools/mars_calc/src/calc_replay_storage.c tools/mars_calc/src/calc_values.c
CALC_GUI_SRCS := tools/mars_calc/src/calc_chooser.c tools/mars_calc/src/calc_desktop.c tools/mars_calc/src/calc_entry.c \
    tools/mars_calc/src/calc_display.c tools/mars_calc/src/calc_icon.c \
    tools/mars_calc/src/calc_key_groups.c \
    tools/mars_calc/src/calc_main.c \
    tools/mars_calc/src/calc_smoke_entry.c \
    tools/mars_calc/src/calc_runtime.c tools/mars_calc/src/calc_settings.c tools/mars_calc/src/calc_shortcuts.c \
    tools/mars_calc/src/calc_skin.c tools/mars_calc/src/calc_window.c
CALC_CORE_OBJS := $(patsubst tools/mars_calc/src/%.c,$(CALC_BUILD_DIR)/%.o,$(CALC_CORE_SRCS))
CALC_GUI_OBJS := $(patsubst tools/mars_calc/src/%.c,$(CALC_BUILD_DIR)/%.o,$(CALC_GUI_SRCS))
CALC_PRECISION_OBJ := $(BUILD_DIR)/tools/mars_precision.o
CALC_GTK_PKG_CONFIG ?= pkg-config
CALC_GTK_CFLAGS ?= $(shell $(CALC_GTK_PKG_CONFIG) --cflags gtk4 gio-unix-2.0 2>/dev/null)
CALC_GTK_LIBS ?= $(shell $(CALC_GTK_PKG_CONFIG) --libs gtk4 2>/dev/null)
CALC_ASSETS := $(CALC_BUILD_DIR)/assets
CALC_INSTALLED_ASSETS := $(DATADIR)/mars/calculator
CALC_SHARED_ART := $(wildcard tools/mars_lab/assets/skins/*.svg)
CALC_PALETTES := tools/mars_lab/assets/css/theme.css tools/mars_lab/assets/css/skins.css
CALC_ICON := tools/mars_calc/assets/org.mars.marscalc.svg
CALC_DESKTOP := tools/mars_calc/assets/org.mars.marscalc.desktop
CALC_HEADERS := $(wildcard tools/mars_calc/include/*.h tools/mars_calc/src/*.h tools/mars_calc/internal/*.h) tools/common/mars_precision.h
CALC_TEST_BIN := $(CALC_BUILD_DIR)/tests/test_calculator
CALC_TEST_SRCS := $(sort $(wildcard tools/mars_calc/tests/*.c))
CALC_TEST_OBJS := $(patsubst tools/mars_calc/tests/%.c,$(CALC_BUILD_DIR)/tests/%.o,$(CALC_TEST_SRCS))
CALC_TEST_SUPPORT_OBJ := $(CALC_BUILD_DIR)/calc_test_support.o
CALC_INCLUDES := -Itools/mars_calc/include -Itools/mars_calc/internal
CALC_TEST_HEADERS := $(wildcard tools/mars_calc/tests/*.h)
CALC_GUI_INPUT_TEST := $(CALC_BUILD_DIR)/tests/gui/test_calc_settings_input
CALC_GUIDE_CAPTURE := $(CALC_BUILD_DIR)/tests/gui/capture_calc_guide
CALC_SCREENSHOT_DIR ?= docs/images/marscalc
CALC_XVFB_RUN ?= xvfb-run
# Exercise the native desktop libraries rather than inherited editor Snap module and locale paths.
# Local fixtures need no remote-volume service; keep its asynchronous metadata writers out of temporary data.
CALC_VERIFY_ENV := env -u LOCPATH -u GIO_MODULE_DIR -u GIO_EXTRA_MODULES -u GTK_PATH -u GTK_EXE_PREFIX \
    -u GTK_DATA_PREFIX -u GDK_PIXBUF_MODULE_FILE -u GDK_PIXBUF_MODULEDIR -u GSK_RENDERER -u GDK_DISABLE

$(CALC_BUILD_DIR)/generate_calc_functions: tools/generate_calc_functions.c tools/mars_calc/internal/calc_keypad_internal.h tools/mars_calc/Makefile $(MARSCALC_STATIC_LIB)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) $(CALC_INCLUDES) $< $(MARSCALC_STATIC_LIB) $(MARSCALC_LDLIBS) -o $@

.PHONY: regenerate-calculator-functions
regenerate-calculator-functions: $(CALC_BUILD_DIR)/generate_calc_functions
	$< tools/mars_calc/data/functions.txt tools/mars_calc/src/calc_catalog.c \
	    tools/mars_calc/data/keypad.txt tools/mars_calc/src/calc_keypad.c

# The calculator owns its headless example dependencies; the README runner consumes this manifest directly.
.PHONY: calculator-readme-inputs
calculator-readme-inputs: $(CALC_CORE_OBJS) $(CALC_PRECISION_OBJ) $(MARSCALC_STATIC_LIB)
	@$(if $(strip $(CALC_README_INPUTS)),$(file >$(CALC_README_INPUTS),$(CALC_CORE_OBJS) $(CALC_PRECISION_OBJ) $(MARSCALC_STATIC_LIB) $(MARSCALC_LDLIBS)),$(error CALC_README_INPUTS is required))

$(CALC_CORE_OBJS) $(CALC_GUI_OBJS) $(CALC_PRECISION_OBJ) $(CALC_TEST_OBJS) $(CALC_TEST_SUPPORT_OBJ): | build-temporary

.PHONY: marscalc calculator calculator-run check-calculator-deps test_calculator clean-calculator \
    install-calculator uninstall-calculator install-marscalc uninstall-marscalc test_calculator_gui calculator-screenshots
marscalc: calculator
calculator: $(CALC_BIN)
calculator-run: calculator
	"$(CALC_BIN)"

# Check development files only when compiling or linking the GUI, never when installing an up-to-date build.
check-calculator-deps:
	@if ! $(CALC_GTK_PKG_CONFIG) --atleast-version=4.12 gtk4; then \
	    printf '%s\n' 'The native calculator requires GTK 4.12 or newer development files.' \
	        'On Ubuntu: sudo apt install libgtk-4-dev' >&2; exit 1; \
	fi

$(CALC_CORE_OBJS) $(CALC_TEST_SUPPORT_OBJ): $(CALC_BUILD_DIR)/%.o: tools/mars_calc/src/%.c $(CALC_HEADERS) tools/mars_calc/Makefile
	@mkdir -p $(@D) $(@D)/.deps
	$(CC) $(CFLAGS) $(CALC_SANITIZER_FLAGS) $(DEPFLAGS) $(INCLUDES) $(CALC_INCLUDES) -c $< -o $@

$(CALC_GUI_OBJS): $(CALC_BUILD_DIR)/%.o: tools/mars_calc/src/%.c $(CALC_HEADERS) tools/mars_calc/Makefile
	+@$(MAKE) --no-print-directory check-calculator-deps
	@mkdir -p $(@D) $(@D)/.deps
	$(CC) $(CFLAGS) $(CALC_SANITIZER_FLAGS) $(DEPFLAGS) $(INCLUDES) $(CALC_GTK_CFLAGS) $(CALC_INCLUDES) \
	    -DCALC_BUILD_ASSETS='"$(abspath $(CALC_ASSETS))"' \
	    -DCALC_INSTALLED_ASSETS='"$(CALC_INSTALLED_ASSETS)"' -c $< -o $@

$(CALC_PRECISION_OBJ): tools/common/mars_precision.h

$(CALC_ASSETS)/.ready: $(CALC_SHARED_ART) $(CALC_PALETTES) $(CALC_ICON) $(CALC_DESKTOP) tools/mars_calc/assets/calculator.css tools/mars_calc/Makefile
	@mkdir -p $(CALC_ASSETS)/css $(CALC_ASSETS)/skins
	$(INSTALL) -m 644 $(CALC_PALETTES) $(CALC_ASSETS)/css/
	$(INSTALL) -m 644 $(CALC_SHARED_ART) $(CALC_ASSETS)/skins/
	$(INSTALL) -m 644 tools/mars_calc/assets/calculator.css $(CALC_ASSETS)/
	$(INSTALL) -m 644 $(CALC_ICON) $(CALC_ASSETS)/
	$(INSTALL) -m 644 $(CALC_DESKTOP) $(CALC_ASSETS)/
	@touch $@

$(CALC_BIN): $(CALC_CORE_OBJS) $(CALC_GUI_OBJS) $(CALC_PRECISION_OBJ) $(MARSCALC_STATIC_LIB) $(CALC_ASSETS)/.ready
	+@$(MAKE) --no-print-directory check-calculator-deps
	$(CC) $(LDFLAGS) $(CALC_SANITIZER_FLAGS) -o $@ $(CALC_CORE_OBJS) $(CALC_GUI_OBJS) $(CALC_PRECISION_OBJ) $(MARSCALC_STATIC_LIB) $(MARSCALC_LDLIBS) $(CALC_GTK_LIBS)

$(CALC_BUILD_DIR)/tests/%.o: tools/mars_calc/tests/%.c $(CALC_HEADERS) $(CALC_TEST_HEADERS) $(TEST_SHARED_HEADERS) tools/mars_calc/Makefile
	@mkdir -p $(@D) $(@D)/.deps
	$(CC) $(CFLAGS) $(DEPFLAGS) $(INCLUDES) $(CALC_INCLUDES) -Itools/mars_calc/tests -c $< -o $@

# The shared harness uses full file/database support; the GUI itself links only libmarscalc.
$(CALC_TEST_BIN): $(CALC_TEST_OBJS) $(CALC_TEST_SUPPORT_OBJ) $(CALC_CORE_OBJS) $(CALC_PRECISION_OBJ) $(TEST_COMMON_HELPER_OBJS) $(STATIC_LIB)
	$(CC) $(LDFLAGS) -Wl,--wrap=fsync,--wrap=rename,--wrap=fwrite,--wrap=fclose,--wrap=fchmodat -o $@ \
	    $(CALC_TEST_OBJS) $(CALC_TEST_SUPPORT_OBJ) $(CALC_CORE_OBJS) $(CALC_PRECISION_OBJ) $(TEST_COMMON_HELPER_OBJS) $(STATIC_LIB) $(LDLIBS)

$(CALC_GUI_INPUT_TEST): tools/mars_calc/tests/gui/test_calc_settings_input.c $(CALC_CORE_OBJS) $(CALC_PRECISION_OBJ) \
    $(MARSCALC_STATIC_LIB) $(CALC_HEADERS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) $(CALC_INCLUDES) $(shell pkg-config --cflags x11 gio-unix-2.0) $< \
	    $(CALC_CORE_OBJS) $(CALC_PRECISION_OBJ) $(MARSCALC_STATIC_LIB) $(MARSCALC_LDLIBS) -o $@ \
	    $(shell pkg-config --libs x11 gio-unix-2.0) -ldl

# This optional real-input fixture owns one virtual display and never changes the user's preferences.
test_calculator_gui: calculator $(CALC_GUI_INPUT_TEST)
	@set -eu; calc_gui_dir=$$(mktemp -d); \
	    trap 'rm -rf "$$calc_gui_dir"' EXIT; \
	    $(INSTALL) -d "$$calc_gui_dir/share/applications"; \
	    $(INSTALL) -m 644 $(CALC_DESKTOP) "$$calc_gui_dir/share/applications/"; \
	    $(CALC_VERIFY_ENV) GIO_USE_VFS=local GDK_BACKEND=x11 GTK_A11Y=none GDK_SCALE=1 GDK_DPI_SCALE=1 \
	    XDG_DATA_HOME="$$calc_gui_dir/share" \
	    PATH="$(abspath $(CALC_BUILD_DIR)):$$PATH" \
	    MARS_CALCULATOR_CONFIG="$$calc_gui_dir/preferences.conf" \
	    $(CALC_XVFB_RUN) -a -s '-screen 0 1024x1200x24 -nolisten tcp' \
	    "$(CALC_GUI_INPUT_TEST)" "$(abspath $(CALC_BIN))"; \
	    $(CALC_VERIFY_ENV) -u MARS_CALCULATOR_CONFIG GIO_USE_VFS=local GDK_BACKEND=x11 GTK_A11Y=none \
	    XDG_CONFIG_HOME="$$calc_gui_dir/single-instance" \
	    XDG_DATA_HOME="$$calc_gui_dir/share" PATH="$(abspath $(CALC_BUILD_DIR)):$$PATH" \
	    dbus-run-session -- $(CALC_XVFB_RUN) -a -s '-screen 0 1024x1200x24 -nolisten tcp' \
	    "$(CALC_GUI_INPUT_TEST)" "$(abspath $(CALC_BIN))" --single-instance

.PHONY: memtest_calculator_gui
# Keep instrumentation separate from the installed release and retain only the latest reports.
memtest_calculator_gui:
	+$(MAKE) --no-print-directory -j1 calculator CALC_BUILD_DIR=$(CALC_MEMORY_BUILD_DIR) \
	    CALC_SANITIZER_FLAGS='$(CALC_MEMORY_FLAGS)'
	@mkdir -p $(CALC_MEMORY_BUILD_DIR)/tests
	$(CC) $(CALC_MEMORY_FLAGS) $(CALC_GTK_CFLAGS) tools/mars_calc/tests/gui/test_calc_gtk_baseline.c \
	    -o $(CALC_MEMORY_BUILD_DIR)/tests/test_calc_gtk_baseline $(CALC_GTK_LIBS)
	@set -eu; calc_memory_dir=$$(mktemp -d); rc=0; calc_memory_libraries=; \
	    trap 'rm -rf "$$calc_memory_dir"' EXIT; \
	    if [ -n "$(CALC_MEMORY_FONTCONFIG_DEBUG)" ]; then \
	        calc_fontconfig="$$($(CALC_GTK_PKG_CONFIG) --variable=libdir fontconfig)/libfontconfig.so.1"; \
	        calc_library_id=$$(readelf -n "$$calc_fontconfig" | sed -n 's/.*Build ID: //p'); \
	        calc_debug_id=$$(readelf -n "$(CALC_MEMORY_FONTCONFIG_DEBUG)" | sed -n 's/.*Build ID: //p'); \
	        if [ -z "$$calc_library_id" ] || [ "$$calc_library_id" != "$$calc_debug_id" ]; then \
	            printf '%s\n' 'Fontconfig debug information does not match the installed library.' >&2; exit 1; \
	        fi; \
	        calc_memory_libraries="$$calc_memory_dir/libraries"; \
	        mkdir -p "$$calc_memory_libraries"; \
	        cp "$$calc_fontconfig" "$$calc_memory_libraries/libfontconfig.so.1"; \
	        cp "$(CALC_MEMORY_FONTCONFIG_DEBUG)" "$$calc_memory_libraries/fontconfig.debug"; \
	        objcopy --remove-section=.gnu_debuglink "$$calc_memory_libraries/libfontconfig.so.1"; \
	        objcopy --add-gnu-debuglink="$$calc_memory_libraries/fontconfig.debug" \
	            "$$calc_memory_libraries/libfontconfig.so.1"; \
	    fi; \
	    for calc_memory_mode in baseline 0 1; do \
	      for calc_memory_view in raw checked; do \
	        calc_memory_log="$(CALC_MEMORY_BUILD_DIR)/tests/memory-gui-$$calc_memory_mode.log"; \
	        calc_lsan="suppressions=$(abspath tools/mars_calc/tests/gui/fontconfig.lsan.supp):print_suppressions=1"; \
	        if [ "$$calc_memory_view" = raw ]; then \
	            calc_memory_log="$(CALC_MEMORY_BUILD_DIR)/tests/memory-gui-$$calc_memory_mode.raw.log"; \
	            calc_lsan=exitcode=0; \
	        fi; \
	        if [ "$$calc_memory_mode" = baseline ]; then \
	            set -- "$(abspath $(CALC_MEMORY_BUILD_DIR))/tests/test_calc_gtk_baseline"; \
	        else \
	            set -- "$(abspath $(CALC_MEMORY_BUILD_DIR))/marscalc" --smoke-test \
	                "$$calc_memory_dir/window-$$calc_memory_mode-$$calc_memory_view.png"; \
	        fi; \
	        if $(CALC_VERIFY_ENV) GIO_USE_VFS=local GDK_BACKEND=x11 GTK_A11Y=none \
	            LD_LIBRARY_PATH="$$calc_memory_libraries" \
	            ASAN_OPTIONS=detect_leaks=1:halt_on_error=1:allow_addr2line=1 UBSAN_OPTIONS=halt_on_error=1 \
	            LSAN_OPTIONS="$$calc_lsan" \
	            MARS_CALCULATOR_CONFIG="$$calc_memory_dir/preferences-$$calc_memory_mode-$$calc_memory_view.conf" \
	            MARS_CALCULATOR_TEST_CLOSE_BUSY="$$calc_memory_mode" \
	            $(CALC_XVFB_RUN) -a -s '-screen 0 1024x1200x24 -nolisten tcp' "$$@" >"$$calc_memory_log" 2>&1; then \
	            if [ "$$calc_memory_view" = raw ]; then \
	                printf 'Raw memory report %s: saved (%s)\n' "$$calc_memory_mode" "$$calc_memory_log"; \
	            else \
	                printf 'Memory check %s: PASS (%s)\n' "$$calc_memory_mode" "$$calc_memory_log"; \
	            fi; \
	        else \
	            printf 'Memory check %s %s: FAIL (%s)\n' "$$calc_memory_mode" "$$calc_memory_view" "$$calc_memory_log"; rc=1; \
	        fi; \
	      done; \
	    done; exit $$rc

$(CALC_GUIDE_CAPTURE): tools/mars_calc/tests/gui/capture_calc_guide.c $(MARSCALC_STATIC_LIB)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDES) $(CALC_GTK_CFLAGS) $(shell pkg-config --cflags x11) $< \
	    $(MARSCALC_STATIC_LIB) $(MARSCALC_LDLIBS) $(CALC_GTK_LIBS) \
	    $(shell pkg-config --libs x11) -ldl -o $@

calculator-screenshots: calculator $(CALC_GUIDE_CAPTURE)
	@set -eu; calc_guide_dir=$$(mktemp -d); \
	    trap 'rm -rf "$$calc_guide_dir"' EXIT; \
	    $(INSTALL) -d "$$calc_guide_dir/share/applications" "$(CALC_SCREENSHOT_DIR)"; \
	    $(INSTALL) -m 644 $(CALC_DESKTOP) "$$calc_guide_dir/share/applications/"; \
	    $(CALC_VERIFY_ENV) GIO_USE_VFS=local GDK_BACKEND=x11 GTK_A11Y=none GDK_SCALE=1 GDK_DPI_SCALE=1 \
	    XDG_DATA_HOME="$$calc_guide_dir/share" PATH="$(abspath $(CALC_BUILD_DIR)):$$PATH" \
	    $(CALC_XVFB_RUN) -a -s '-screen 0 1400x1400x24 -nolisten tcp' \
	    "$(CALC_GUIDE_CAPTURE)" "$(abspath $(CALC_BIN))" "$(abspath $(CALC_SCREENSHOT_DIR))" "$$calc_guide_dir"

install-marscalc: install-calculator
uninstall-marscalc: uninstall-calculator

install-calculator: calculator
	$(INSTALL) -d "$(DESTDIR)$(PREFIX)/bin" "$(DESTDIR)$(DATADIR)/applications" \
	    "$(DESTDIR)$(CALC_INSTALLED_ASSETS)/css" "$(DESTDIR)$(CALC_INSTALLED_ASSETS)/skins" \
	    "$(DESTDIR)$(DATADIR)/icons/hicolor/scalable/apps"
	$(INSTALL) -m 755 $(CALC_BIN) "$(DESTDIR)$(PREFIX)/bin/marscalc"
	rm -f "$(DESTDIR)$(DATADIR)/applications/marscalc.desktop"
	$(INSTALL) -m 644 $(CALC_DESKTOP) "$(DESTDIR)$(DATADIR)/applications/"
	$(INSTALL) -m 644 $(CALC_ICON) "$(DESTDIR)$(DATADIR)/icons/hicolor/scalable/apps/"
	$(INSTALL) -m 644 $(CALC_PALETTES) "$(DESTDIR)$(CALC_INSTALLED_ASSETS)/css/"
	$(INSTALL) -m 644 $(CALC_SHARED_ART) "$(DESTDIR)$(CALC_INSTALLED_ASSETS)/skins/"
	$(INSTALL) -m 644 tools/mars_calc/assets/calculator.css "$(DESTDIR)$(CALC_INSTALLED_ASSETS)/"
	$(INSTALL) -m 644 $(CALC_ICON) "$(DESTDIR)$(CALC_INSTALLED_ASSETS)/"
	$(INSTALL) -m 644 $(CALC_DESKTOP) "$(DESTDIR)$(CALC_INSTALLED_ASSETS)/"

uninstall-calculator:
	rm -f "$(DESTDIR)$(PREFIX)/bin/marscalc" "$(DESTDIR)$(DATADIR)/applications/marscalc.desktop"
	rm -f "$(DESTDIR)$(DATADIR)/applications/org.mars.marscalc.desktop" \
	    "$(DESTDIR)$(DATADIR)/icons/hicolor/scalable/apps/org.mars.marscalc.svg"
	rm -rf "$(DESTDIR)$(CALC_INSTALLED_ASSETS)"
	rm -rf "$(DESTDIR)$(DATADIR)/marscalc/icons"

clean-calculator:
	rm -rf tools/mars_calc/build

-include $(wildcard $(CALC_BUILD_DIR)/.deps/*.d $(CALC_BUILD_DIR)/tests/.deps/*.d)
endif
