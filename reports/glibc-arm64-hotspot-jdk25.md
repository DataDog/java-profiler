---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 07:50:27 EST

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
| CPU Cores (start) | 64 |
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
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796993182 64
1796993187 64
1796993192 64
1796993197 64
1796993202 64
1796993207 64
1796993212 64
1796993217 64
1796993222 64
1796993227 64
1796993232 64
1796993237 64
1796993242 64
1796993247 64
1796993252 64
1796993257 64
1796993262 64
1796993267 64
1796993272 64
1796993277 64
```
</details>

---

