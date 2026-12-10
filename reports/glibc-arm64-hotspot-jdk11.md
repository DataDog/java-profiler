---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 12:58:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 13 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 12 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 13-44 cores)</summary>

```
1796925287 13
1796925292 13
1796925297 13
1796925302 13
1796925307 13
1796925312 13
1796925317 13
1796925322 13
1796925327 13
1796925332 13
1796925337 13
1796925342 13
1796925347 13
1796925352 44
1796925357 44
1796925362 44
1796925368 44
1796925373 44
1796925378 44
1796925383 44
```
</details>

---

