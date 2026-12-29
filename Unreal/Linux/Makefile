# Run make -f Linux/Makefile from Unreal/ with the baked city already present.
src := Source/DhakaLife
objects := $(addprefix Linux/obj/,Simulation.o City.o Culture.o Infrastructure.o Streetscape.o Skyline.o Navigation.o Traffic.o Commutes.o Player.o Population.o Commerce.o Household.o Residents.o Social.o Weather.o Walking.o OnlineStore.o)
PG_INCLUDE ?= /usr/include/postgresql
CPPFLAGS += -I$(src) -I$(PG_INCLUDE)
CXXFLAGS += -std=c++20 -O2 -Wall -Wextra -MMD -MP
Linux/dhaka-server: $(objects) Linux/obj/Server.o
	$(CXX) $^ -o $@.new -lz -ldl
	mv $@.new $@
.PHONY: simulation
simulation: $(objects)
Linux/obj:
	mkdir -p $@
Linux/obj/Server.o: Linux/Server.cpp | Linux/obj
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
Linux/obj/%.o: $(src)/%.cpp | Linux/obj
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@
-include $(objects:.o=.d) Linux/obj/Server.d
