---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 11:25:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 12 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (3 unique values: 12-60 cores)</summary>

```
1797956380 60
1797956385 40
1797956390 40
1797956395 40
1797956400 40
1797956405 40
1797956410 40
1797956415 40
1797956420 40
1797956425 40
1797956430 40
1797956435 40
1797956440 40
1797956445 40
1797956450 40
1797956455 40
1797956460 40
1797956465 40
1797956470 40
1797956475 12
```
</details>

---

