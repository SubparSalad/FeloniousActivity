# Builds the save stress tools under Clang's memory and number checks. Use run.sh, not this.
REPO := $(shell git rev-parse --show-toplevel)
HERE := $(REPO)/Tools/stress-saves
SIM := $(REPO)/Plugins/FeloniousSim
SRC := $(SIM)/Source/FeloniousSim
CXX := clang++
B ?= /tmp/felonious-stress/build
F ?= -O2 -g -fno-omit-frame-pointer -fsanitize=address,undefined,float-divide-by-zero -fsanitize-recover=undefined,float-divide-by-zero
# run.sh suite builds these test files with $(QUICK) (-O0) after the other flags: optimizing one took longer than its
# tests gain by it. The others, and any new file, are optimized as before. The checks are the same in both.
QUICK ?=
QUICK_TESTS := BankSaveTests BrickSaveTests BudStoryTests CaseSaveTests CraftTrailTests CrewSaveTests CustodySaveTests \
	DaySaveTests DeputySaveTests DryingTargetTests FrontSaveTests FuzzGrowTests FuzzSellTests GearSaveTests \
	GrowRoomSaveTests GrowersCutTests HomemadeGearTests InvestigatorAttackTests InvestigatorBalanceTests \
	PreRollSaveTests ProductSaveTests PropertySaveTests RecipeLearningTests RivalSaveTests RoadSaveTests \
	RunEndTests SaveFixtureTests SessionLogTests
INC := -I $(SRC)/Public -I $(SRC)/Private -I $(SIM)/Tests -I $(HERE) -I $(B)
# The save systems with files of their own: looked for on every build, and written only when they changed.
LIST := $(B)/SaveSystemList.h
# The models and test files are found as Tools/test-sim.sh finds them, so a new one is built here too.
FIND = $(shell bash -c 'source "$$1" && "$$2" "$$3"' bash "$(REPO)/Tools/sim-files.sh" $(1) "$(REPO)")
MODELS := $(call FIND,sim_models)
TESTS := $(call FIND,sim_test_files)
ifeq ($(and $(MODELS),$(TESTS)),)
$(error Tools/sim-files.sh found no models or no test files)
endif
MOBJ := $(addprefix $(B)/,$(addsuffix .o,$(notdir $(MODELS))))
TOBJ := $(addprefix $(B)/t/,$(addsuffix .o,$(TESTS)))
$(addprefix $(B)/t/,$(addsuffix .o,$(QUICK_TESTS))): TEST_F := $(QUICK)
vpath %.cpp $(addprefix $(SRC)/Private/,$(sort $(dir $(MODELS))))

$(MOBJ): $(B)/%.o: %.cpp
	@mkdir -p $(B)
	@$(CXX) -std=c++20 -fno-exceptions -fno-rtti $(F) $(INC) -MMD -MP -c $< -o $@
.PHONY: FORCE
$(LIST): FORCE
	@mkdir -p $(B)
	@bash -c 'source "$$1" && sim_save_list "$$2" "$$3"' bash "$(REPO)/Tools/sim-files.sh" "$(REPO)" "$@"
$(B)/t/%.o: $(SIM)/Tests/%.cpp | $(LIST)
	@mkdir -p $(B)/t
	@$(CXX) -std=c++20 $(F) $(TEST_F) $(INC) -MMD -MP -c $< -o $@
$(B)/%.tool.o: $(HERE)/%.cpp | $(LIST)
	@mkdir -p $(B)
	@$(CXX) -std=c++20 $(F) $(INC) -MMD -MP -c $< -o $@
$(B)/sim-tests: $(MOBJ) $(TOBJ)
	@$(CXX) $(F) $^ -o $@
$(B)/random-tests: $(B)/t/SaveStressTests.o $(B)/t/TestMain.o $(MOBJ)
	@$(CXX) $(F) $^ -o $@
$(B)/fuzz_sections: $(B)/fuzz_sections.tool.o $(MOBJ)
	@$(CXX) $(F) -fsanitize=fuzzer $^ -o $@
# The simulated players write the session logs.
$(B)/replay-session: $(REPO)/Tools/playtest/ReplaySession.cpp $(MOBJ)
	@$(CXX) -std=c++20 -O1 $(F) $(INC) $^ -o $@
$(B)/%: $(B)/%.tool.o $(MOBJ)
	@$(CXX) $(F) $^ -o $@
# For Tools/tests/test_sim_files.py: what would be built.
.PHONY: list
list:
	@printf '%s\n' $(MODELS) $(TESTS)
.SECONDARY:
# Anything whose headers changed is built again.
-include $(wildcard $(B)/*.d $(B)/t/*.d)
