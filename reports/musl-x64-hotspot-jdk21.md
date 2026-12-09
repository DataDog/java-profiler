---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 11:44:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 70 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 11 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 70-81 cores)</summary>

```
1796834347 70
1796834352 70
1796834357 70
1796834362 70
1796834367 70
1796834372 70
1796834377 70
1796834382 79
1796834387 79
1796834392 79
1796834397 79
1796834402 79
1796834407 79
1796834412 79
1796834417 79
1796834422 79
1796834427 79
1796834432 81
1796834437 81
1796834442 81
```
</details>

---

