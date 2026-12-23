# Resume: check of build weeks 1 to 26

- **Status:** done, pull request open (docs only).
- **Done:** every name in weeks 1 to 26 checked against Plugins/FeloniousSim, Data, SourceArt and Tools; 26 fixes in five week files; disk room note in project-setup.md step 3.
- **Decisions:** things the code lacks but a week's prompt asks Claude to build were left alone (event list, BPI_Usable, Request nodes, Tell Player).
- **Open questions:** a friend who joins while a door is open probably hears it open once (weeks 19 to 22, UpdateSwing from OnRep_bOpen); needs a design choice.
- **Open questions:** week 3's prompt has the wheel send AdjustUp/AdjustDown while prompts name the action Adjust; "he tries again tomorrow" (week 14) isn't a rule in the model.
- **Not checkable without the editor:** menu paths, node names, timings (12 s, 33 s, 45 s), the solo Print String having no `Server:` prefix.
- **Next:** 1) merge when checks pass. 2) decide the door sound on join. 3) measure Unreal 5.9's zip and folder size.
- **Risks:** guides drift again when the plugin changes; Tools/check-docs.py catches names, not order of steps.
