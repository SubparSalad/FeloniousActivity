The simulation's test script finds its models and test files by itself (`Tools/sim-files.sh`),
and so do the speed check and the memory checks. Every pull request
with a new model or a new test file used to add its name to one long line in `Tools/test-sim.sh`, and that line
conflicted 38 times in two days. A new file now needs no line anywhere. The script stops if a test written in a test
file wasn't built, so none can be left out without anybody noticing. Test files run by the alphabet, with the long
playthroughs last as before.
