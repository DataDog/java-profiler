---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 22:36:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 8 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 48-65 cores)</summary>

```
1797478295 60
1797478300 60
1797478305 60
1797478310 60
1797478315 60
1797478320 60
1797478325 58
1797478330 58
1797478335 58
1797478340 58
1797478345 58
1797478350 58
1797478355 58
1797478360 58
1797478365 58
1797478370 48
1797478375 48
1797478380 65
1797478385 65
1797478390 65
```
</details>

---

