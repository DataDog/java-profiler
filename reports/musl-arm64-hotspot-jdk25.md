---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-18 05:38:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 19 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 19-64 cores)</summary>

```
1797589951 19
1797589956 19
1797589961 19
1797589966 19
1797589972 24
1797589977 24
1797589982 19
1797589987 19
1797589992 19
1797589997 19
1797590002 19
1797590007 19
1797590012 19
1797590017 19
1797590022 19
1797590027 19
1797590032 24
1797590037 24
1797590042 24
1797590047 24
```
</details>

---

