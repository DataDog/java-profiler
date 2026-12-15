---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 10:34:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 45 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 9 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 45-65 cores)</summary>

```
1797348577 45
1797348582 45
1797348587 45
1797348592 47
1797348597 47
1797348602 56
1797348607 56
1797348612 56
1797348617 56
1797348622 56
1797348627 56
1797348632 56
1797348637 56
1797348642 56
1797348647 64
1797348652 64
1797348657 65
1797348662 65
1797348667 65
1797348672 65
```
</details>

---

