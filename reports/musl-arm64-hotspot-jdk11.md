---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 04:50:54 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 27 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 35 |
| Sample Rate | 0.58/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 27-59 cores)</summary>

```
1797500756 59
1797500761 27
1797500766 27
1797500771 27
1797500776 27
1797500781 27
1797500786 27
1797500791 27
1797500796 27
1797500801 27
1797500806 27
1797500811 27
1797500816 27
1797500821 27
1797500826 27
1797500831 27
1797500836 27
1797500841 27
1797500846 27
1797500851 27
```
</details>

---

