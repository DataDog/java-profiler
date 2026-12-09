---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 10:49:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1144 |
| Sample Rate | 19.07/sec |
| Health Score | 1192% |
| Threads | 15 |
| Allocations | 827 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1374 |
| Sample Rate | 22.90/sec |
| Health Score | 1431% |
| Threads | 19 |
| Allocations | 882 |

<details>
<summary>CPU Timeline (4 unique values: 55-64 cores)</summary>

```
1796831168 60
1796831173 60
1796831178 60
1796831183 60
1796831188 60
1796831193 60
1796831198 60
1796831203 60
1796831208 60
1796831213 60
1796831218 60
1796831223 60
1796831228 55
1796831233 55
1796831238 55
1796831243 55
1796831248 59
1796831253 59
1796831258 59
1796831263 59
```
</details>

---

