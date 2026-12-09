---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 10:23:11 EST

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
| CPU Cores (start) | 58 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 12 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 10 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 58-85 cores)</summary>

```
1796829474 58
1796829479 58
1796829484 58
1796829489 58
1796829494 58
1796829499 58
1796829504 58
1796829509 58
1796829514 58
1796829519 58
1796829524 58
1796829529 58
1796829534 58
1796829539 58
1796829544 58
1796829549 58
1796829554 58
1796829559 85
1796829564 85
1796829569 85
```
</details>

---

