---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:39:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 13 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 8 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 10 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 13-33 cores)</summary>

```
1797269725 31
1797269730 31
1797269735 31
1797269740 31
1797269745 31
1797269750 31
1797269755 31
1797269760 31
1797269765 31
1797269770 31
1797269775 31
1797269780 31
1797269785 31
1797269790 31
1797269795 31
1797269800 31
1797269805 33
1797269810 33
1797269815 33
1797269820 33
```
</details>

---

