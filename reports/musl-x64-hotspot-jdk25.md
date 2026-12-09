---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:58:34 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 46-55 cores)</summary>

```
1796846058 46
1796846063 46
1796846068 46
1796846073 46
1796846078 46
1796846083 48
1796846088 48
1796846093 48
1796846098 48
1796846103 48
1796846108 48
1796846113 48
1796846118 48
1796846123 48
1796846128 48
1796846133 48
1796846138 48
1796846143 48
1796846148 48
1796846153 46
```
</details>

---

