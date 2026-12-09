---
layout: default
title: musl-arm64-hotspot-jdk8
---

## musl-arm64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 10:49:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 915 |
| Sample Rate | 15.25/sec |
| Health Score | 953% |
| Threads | 12 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1037 |
| Sample Rate | 17.28/sec |
| Health Score | 1080% |
| Threads | 15 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 44-64 cores)</summary>

```
1796831158 47
1796831163 47
1796831168 47
1796831173 47
1796831178 47
1796831183 47
1796831188 47
1796831193 47
1796831198 47
1796831203 47
1796831208 47
1796831213 47
1796831218 47
1796831223 47
1796831228 47
1796831233 47
1796831238 47
1796831243 47
1796831248 47
1796831253 64
```
</details>

---

