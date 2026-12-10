---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 13:38:05 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 92 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 74-92 cores)</summary>

```
1796927603 74
1796927608 74
1796927613 74
1796927618 74
1796927623 74
1796927628 74
1796927633 74
1796927638 74
1796927643 74
1796927648 74
1796927653 74
1796927658 74
1796927663 83
1796927668 83
1796927673 83
1796927678 83
1796927683 83
1796927688 83
1796927693 83
1796927698 83
```
</details>

---

