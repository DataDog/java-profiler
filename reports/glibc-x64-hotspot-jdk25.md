---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 05:22:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (2 unique values: 62-82 cores)</summary>

```
1796984303 62
1796984308 62
1796984313 62
1796984318 62
1796984323 62
1796984328 62
1796984333 62
1796984338 62
1796984343 62
1796984348 62
1796984353 62
1796984358 82
1796984363 82
1796984368 82
1796984373 82
1796984378 82
1796984383 82
1796984388 82
1796984393 82
1796984398 82
```
</details>

---

