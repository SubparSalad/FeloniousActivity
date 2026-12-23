IDLE: merged in pull request 201
Frozen decisions touched: Growing (flowering trigger only; FlowerTriggerLightHours keeps its meaning and value)
Done: flowering needs one unbroken night of 24 - FlowerTriggerLightHours hours (PlantModel.cpp, Vegetative case); four cases in PlantModelTests.cpp
Checked: PlantGrowthComponent passes 0 light when the lamp is off, so a dark hour is dark; version-one fingerprints unchanged
Open questions: none
Next 3 actions: none; broken nights during flowering are in docs/resume/broken-nights.md
New risks: the 24-hour ring joins newest hours to oldest, so right after a timing change two partial nights can count as one (noted in PlantModel.cpp); room light leaks do not reach the plant yet
