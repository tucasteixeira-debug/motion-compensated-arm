# experiments/

One subfolder per experimental condition. Each will contain:

- `protocol.md`: exactly what was run, how many trials, and how it was measured
- processed results, kept small: summary tables and figures
- the analysis that produced them, or a pointer to it in `src/`

## Planned conditions

None of these folders exists yet: each is created when its first result does. The conditions follow the project's method, in order.

| Folder | Condition | What it gives |
|---|---|---|
| `01-scripted-motion/` | A fixed, non-learned move to one pose, repeated at least 30 times, measured by the camera rig | The miss: mechanical + control repeatability |
| `02-bench-servo/` | Tests on a spare servo driven from the ESP32 ([`esp32/`](../esp32/)): step responses at several gains, a fitted joint model, the bus timing, my own loop against the servo's | What the servo's loop and my own loop can and cannot fix |
| `03-anatomy/` | Each source's share, predicted from the bench and the kinematics, then measured on the arm | The error budget |
| `04-closed-loop/` | The loop closed at the level the budget points to, same pose before and after | The before/after repeatability |
| `05-learned-policy/` | One imitation-learning policy on the same task, before and after the fix | Whether the precision underneath changes its success rate |

## Ground rule

Precision is never judged using the arm's own encoders or cameras. Every result here comes from an independent measurement.

## Large files

Raw recordings, datasets and model checkpoints are not stored in git. Datasets are published to the Hugging Face Hub and linked from the relevant `protocol.md`.
