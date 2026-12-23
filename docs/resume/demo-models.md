STATUS: pull request open, waiting on checks, then merge.
Job: original 3D models of the plant, grow lamp, zip bags and pocket scale for the first demo. Branch claude/project-thread-ts72k1, one PR.
Decisions: made in code on meshkit (no Blender files, no downloads); same file names, pivots and sizes as the gray boxes; buds shared through Tools/budkit.py; vertex colors stored as bytes; the bags' film is Demo_BagFilm.
Done: Tools/make-demo-plant.py (19 files: 4 stages, Thirsty/Hungry/Burnt of each, Overripe, Dead, SM_Bud), Tools/make-demo-gear.py (lamp, scale, 3 bags), tests (Tools/tests/test_demo_models.py), SourceArt/README.md, build weeks 5 to 7, art log rows.
Checked: Khronos glTF validator clean, check-repo and test-tools pass, renders looked at in Blender. Not tried in Unreal.
Open questions: none for d.
Next 3 actions: merge when checks pass; nothing else.
Risks: see-through film and two-sided leaves can look different in Unreal; a plant stunted far below its stage's size can still dip its leaves into the soil at full droop.
