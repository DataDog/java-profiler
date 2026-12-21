---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-21 05:36:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 188 |
| Sample Rate | 3.13/sec |
| Health Score | 196% |
| Threads | 8 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797849149 32
1797849154 32
1797849159 32
1797849164 32
1797849169 32
1797849174 32
1797849179 32
1797849184 32
1797849189 32
1797849194 32
1797849199 32
1797849204 32
1797849209 32
1797849214 32
1797849219 32
1797849224 32
1797849229 32
1797849234 32
1797849239 32
1797849244 32
```
</details>

---

