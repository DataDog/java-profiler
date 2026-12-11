---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 04:35:45 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 189 |
| Sample Rate | 3.15/sec |
| Health Score | 197% |
| Threads | 14 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 42 |
| Sample Rate | 0.70/sec |
| Health Score | 44% |
| Threads | 11 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (5 unique values: 64-76 cores)</summary>

```
1796981378 74
1796981383 74
1796981388 74
1796981393 74
1796981398 74
1796981403 74
1796981408 74
1796981413 72
1796981418 72
1796981423 72
1796981428 72
1796981433 72
1796981438 72
1796981443 72
1796981448 74
1796981453 74
1796981458 74
1796981463 76
1796981468 76
1796981473 76
```
</details>

---

