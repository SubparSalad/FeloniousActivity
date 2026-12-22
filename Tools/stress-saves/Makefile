# Builds the save stress tools under Clang's memory and number checks. Use run.sh, not this.
REPO := $(shell git rev-parse --show-toplevel)
HERE := $(REPO)/Tools/stress-saves
SIM := $(REPO)/Plugins/FeloniousSim
SRC := $(SIM)/Source/FeloniousSim
CXX := clang++
B ?= /tmp/felonious-stress/build
F ?= -O2 -g -fno-omit-frame-pointer -fsanitize=address,undefined,float-divide-by-zero -fsanitize-recover=undefined,float-divide-by-zero
INC := -I $(SRC)/Public -I $(SRC)/Private -I $(SIM)/Tests -I $(HERE)
# The model and test lists come from Tools/test-sim.sh, so a new file there is built here too.
MODELS := $(shell sed -n '/^for Model in/,/; do$$/p' $(REPO)/Tools/test-sim.sh | tr ' \\;' '\n' | grep /)
TESTS := $(shell sed -n 's/^TEST_FILES=(\(.*\))/\1/p' $(REPO)/Tools/test-sim.sh)
MOBJ := $(addprefix $(B)/,$(addsuffix .o,$(notdir $(MODELS))))
TOBJ := $(addprefix $(B)/t/,$(addsuffix .o,$(TESTS)))
vpath %.cpp $(addprefix $(SRC)/Private/,$(sort $(dir $(MODELS))))

$(MOBJ): $(B)/%.o: %.cpp
	@mkdir -p $(B)
	@$(CXX) -std=c++20 -fno-exceptions -fno-rtti $(F) $(INC) -MMD -MP -c $< -o $@
$(B)/t/%.o: $(SIM)/Tests/%.cpp
	@mkdir -p $(B)/t
	@$(CXX) -std=c++20 $(F) $(INC) -MMD -MP -c $< -o $@
$(B)/%.tool.o: $(HERE)/%.cpp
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
.SECONDARY:
# Anything whose headers changed is built again.
-include $(wildcard $(B)/*.d $(B)/t/*.d)
