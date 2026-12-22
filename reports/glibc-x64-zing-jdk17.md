---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-22 09:40:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 74-87 cores)</summary>

```
1797950209 87
1797950214 87
1797950219 87
1797950224 87
1797950229 87
1797950234 87
1797950239 87
1797950244 78
1797950249 78
1797950254 78
1797950259 78
1797950264 76
1797950269 76
1797950274 76
1797950279 76
1797950284 76
1797950289 76
1797950294 76
1797950299 76
1797950304 76
```
</details>

---

