---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 06:43:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 39-47 cores)</summary>

```
1797939539 47
1797939544 47
1797939549 47
1797939554 47
1797939559 47
1797939564 47
1797939569 47
1797939574 47
1797939579 47
1797939584 42
1797939589 42
1797939594 42
1797939599 42
1797939604 42
1797939609 42
1797939614 42
1797939619 42
1797939624 42
1797939629 42
1797939634 39
```
</details>

---

