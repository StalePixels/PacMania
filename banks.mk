# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := game rules
SP_BANK_game := 12
SP_BANK_rules := 13
SP_PAGE_NAMES := boot disk tunes
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_tunes := 31

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_15_H=0xC000 -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_game := 
SP_ASSETS_rules := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_tunes := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank game: 16K bank 12, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_game)),$(TMP_DIR)/bank_game.o)
$(TMP_DIR)/bank_game.o: $(call sp_lst_files,src/game/game.lst) $(SP_ASSETS_game) $(DEPS) | dirs
	$(SAY) "  CC    bank game (src/game/game.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_12 --constsegBANK_12 \
		--datasegBANK_12 --bsssegBANK_12 \
		$(SP_SRCS_game) -o$@

# Bank rules: 16K bank 13, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_13 --constsegBANK_13 \
		--datasegBANK_13 --bsssegBANK_13 \
		$(SP_SRCS_rules) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page tunes: 8K page 31 (second half of 16K bank 15), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_tunes)),$(TMP_DIR)/page_tunes.o)
$(TMP_DIR)/page_tunes.o: $(call sp_lst_files,src/tunes/tunes.lst) $(SP_ASSETS_tunes) $(DEPS) | dirs
	$(SAY) "  CC    page tunes (src/tunes/tunes.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_15_H --constsegBANK_15_H \
		--datasegBANK_15_H --bsssegBANK_15_H \
		$(SP_SRCS_tunes) -o$@
