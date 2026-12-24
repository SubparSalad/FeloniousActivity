# Broken tables fail checks

## Custody rows saying "Later"

- **The choice:** the game's custody loader doesn't know the word `Later`, and the data check did allow it.
- **Picked:** the check refuses it in the 11 custody tables the loader reads. To hold a custody row back, use a version such as `Update5`.
- **Why:** it changes only the check, and the case file's tables already work this way.
- **The other option:** teach the game's loader to read `Later`, so custody rows can be parked like other rows.
