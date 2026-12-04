---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-04 00:04:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 5 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 37-63 cores)</summary>

```
1796360457 37
1796360462 37
1796360467 37
1796360472 37
1796360477 37
1796360482 37
1796360487 37
1796360492 37
1796360497 37
1796360502 63
1796360507 63
1796360512 63
1796360517 63
1796360522 63
1796360527 63
1796360532 63
1796360537 63
1796360542 63
1796360547 63
1796360552 63
```
</details>

---

