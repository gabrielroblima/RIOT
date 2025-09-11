# TinyContainer
#
#  Copyright (C) 2025 Orange
#
# This file is subject to the terms and conditions of the GNU Lesser
# General Public License v2.1. See the file LICENSE in the top level
# directory for more details.

EP = $(shell find * -type d)
EP_H = $(shell for d in $(EP); do \
         test -f "$${d}/$${d}.c" \
         && test -f "$${d}/$${d}.h" \
         && test -f "$${d}/endpoint_id" \
         && echo "$${d}/$${d}.h"; \
done)
EP_ID = $(foreach f,$(EP_H),$(dir $(f))endpoint_id)
EP_C = $(EP_H:.h=.c)
DIRS += $(shell for d in $(EP); do \
         test -f "$${d}/$${d}.c" \
         && test -f "$${d}/$${d}.h" \
         && test -f "$${d}/endpoint_id" \
         && echo "$${d}"; \
done)
ALL_H = endpoints.h Makefile.include

all: $(ALL_H)

.SILENT: debug

debug:
	echo "DIRS=$(DIRS)"
	echo "EP_H=$(EP_H)"
	echo "EP_ID=$(EP_ID)"
	echo "ALL_H=$(ALL_H)"

endpoints.h: $(EP_H) $(EP_ID)
	> $@
	echo "#include \"shell.h\"" >> $@
	@for f in $(EP_H); do \
		echo "#include \"$$f\"" >> $@; \
	done
	echo >> $@
	echo "const char * endpoints_name[] = {" >> $@
	@for f in $(EP_H); do \
		echo "    \"$$(basename $$f .h)\"," >> $@; \
	done
	echo "};" >> $@
	echo >> $@
	echo "uint32_t endpoints_id[] = {" >> $@
	@for f in $(EP_H); do \
		echo "    $$(cat $$(basename $$f .h)/endpoint_id)," >> $@; \
	done
	echo "};" >> $@
	echo >> $@
	echo "void endpoints_init(void) {" >> $@
	@for f in $(EP_H); do \
		echo "    $$(basename $$f .h)_init();" >> $@; \
	done
	echo "}" >> $@
	echo >> $@
	echo "typedef int(*io_func_t)(uint8_t*, size_t);" >> $@
	echo >> $@
	echo "io_func_t endpoints_read[] = {" >> $@
	@for f in $(EP_H); do \
		grep -q -s "$$(basename $$f .h)_read" $$f && \
		echo "    $$(basename $$f .h)_read," >> $@ || \
		echo "    NULL," >> $@; \
	done
	echo "};" >> $@
	echo >> $@
	echo "io_func_t endpoints_write[] = {" >> $@
	@for f in $(EP_H); do \
		grep -q -s "$$(basename $$f .h)_write" $$f && \
		echo "    $$(basename $$f .h)_write," >> $@ || \
		echo "    NULL," >> $@; \
	done
	echo "};" >> $@
	echo >> $@
	echo "shell_command_handler_t endpoints_cmd[] = {" >> $@
	@for f in $(EP_H); do \
		grep -q -s "$$(basename $$f .h)_cmd" $$f && \
		echo "    $$(basename $$f .h)_cmd," >> $@ || \
		echo "    NULL," >> $@; \
	done
	echo "};" >> $@

Makefile.include: $(DIRS)
	@for f in $(EP_C); do \
		echo -n "SRC += \"$$"; \
		echo "(CURDIR)/io/$${f}\""; \
	done > $@
	echo >> $@
	@for d in $(DIRS); do \
		test -f $${d}/Makefile.include && \
                echo -n "include " && \
		echo -n "$$" && \
		echo "(CURDIR)/io/$${d}/Makefile.include" || \
		: ; \
	done >> $@

.SILENT: clean

clean:
	rm -f $(ALL_H)
