---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-04 00:04:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 11 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 43-57 cores)</summary>

```
1796360462 55
1796360467 55
1796360472 55
1796360477 55
1796360482 57
1796360487 57
1796360492 47
1796360497 47
1796360502 47
1796360507 47
1796360512 47
1796360517 47
1796360522 47
1796360527 47
1796360532 43
1796360537 43
1796360542 43
1796360547 43
1796360552 43
1796360557 43
```
</details>

---

