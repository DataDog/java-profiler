---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:06:02 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 145 |
| Sample Rate | 2.42/sec |
| Health Score | 151% |
| Threads | 14 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 54-56 cores)</summary>

```
1796925529 56
1796925534 56
1796925539 56
1796925544 56
1796925549 56
1796925554 56
1796925559 56
1796925564 56
1796925569 56
1796925574 56
1796925579 56
1796925584 56
1796925589 56
1796925594 56
1796925599 56
1796925604 54
1796925609 54
1796925614 54
1796925619 54
1796925624 54
```
</details>

---

