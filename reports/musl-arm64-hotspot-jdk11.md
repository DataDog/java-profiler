---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 10:52:01 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 11 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 34-54 cores)</summary>

```
1796831093 39
1796831098 34
1796831103 34
1796831108 34
1796831113 34
1796831118 34
1796831123 34
1796831128 54
1796831133 54
1796831138 54
1796831143 37
1796831148 37
1796831153 37
1796831158 37
1796831163 37
1796831168 37
1796831173 37
1796831178 37
1796831183 37
1796831188 37
```
</details>

---

