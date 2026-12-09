---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 10:49:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1477 |
| Sample Rate | 24.62/sec |
| Health Score | 1539% |
| Threads | 14 |
| Allocations | 836 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1454 |
| Sample Rate | 24.23/sec |
| Health Score | 1514% |
| Threads | 18 |
| Allocations | 958 |

<details>
<summary>CPU Timeline (5 unique values: 64-92 cores)</summary>

```
1796831138 66
1796831143 66
1796831148 66
1796831153 66
1796831158 66
1796831163 66
1796831168 66
1796831173 64
1796831178 64
1796831183 64
1796831188 64
1796831193 64
1796831198 64
1796831203 92
1796831208 92
1796831213 85
1796831218 85
1796831223 87
1796831228 87
1796831233 87
```
</details>

---

