# Scratch harness build. make -j4 TREE=/tmp/mut/tree/FeloniousSim OBJ=/tmp/mut/obj
CXX ?= g++
TREE ?= /tmp/mut/tree/FeloniousSim
OBJ ?= /tmp/mut/obj
OPT ?= -O2
HARD ?=
P := $(TREE)/Source/FeloniousSim/Private
MODELS := Growing/PlantModel Crafting/CraftModel Economy/EconomyModel Economy/RegularsModel Heat/HeatModel \
  Laundering/LaunderingModel Crew/CrewModel Case/CaseModel Hallway/HallwayModel Hallway/HallwayEconomy \
  Progression/SkillModel Progression/SkillHooks Progression/Carryover Saving/SaveFields Saving/SaveStore Saving/SaveSections \
  Saving/EconomySaveSections Saving/HeatSaveSections Saving/ProductSaveSections Saving/RegularsSave Playtest/SessionLog
TESTS := PlantModelTests SaveTests HeatModelTests HeatSaveTests ProductSaveTests EconomyModelTests EconomySaveTests CraftModelTests \
  LaunderingModelTests RegularsModelTests CaseModelTests HallwayModelTests SkillModelTests CrewModelTests SessionLogTests WeekPlaythroughTests
MO := $(foreach m,$(MODELS),$(OBJ)/$(notdir $(m)).o)
TO := $(foreach t,$(TESTS),$(OBJ)/$(t).o)
COMMON := -std=c++20 $(OPT) -w -D_GLIBCXX_ASSERTIONS -include /tmp/mut/tool/MutRuntime.h -I $(TREE)/Source/FeloniousSim/Public -I $(TREE)/Tests -MMD -MP $(HARD)
$(OBJ)/sim-tests: $(MO) $(TO) $(OBJ)/runner.o
	$(CXX) $(HARD) $(MO) $(TO) $(OBJ)/runner.o -o $@
define MODEL
$(OBJ)/$(notdir $(1)).o: $(P)/$(1).cpp /tmp/mut/tool/MutRuntime.h
	$(CXX) $(COMMON) -fno-exceptions -fno-rtti -c $$< -o $$@
endef
$(foreach m,$(MODELS),$(eval $(call MODEL,$(m))))
define TEST
$(OBJ)/$(1).o: $(TREE)/Tests/$(1).cpp /tmp/mut/tool/MutRuntime.h
	$(CXX) $(COMMON) -c $$< -o $$@
endef
$(foreach t,$(TESTS),$(eval $(call TEST,$(t))))
$(OBJ)/runner.o: /tmp/mut/tool/runner.cpp $(TREE)/Tests/TestFramework.h
	$(CXX) -std=c++20 -O2 -w -I $(TREE)/Tests -c $< -o $@
-include $(wildcard $(OBJ)/*.d)
