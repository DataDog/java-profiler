---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 06:35:32 EST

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
| CPU Cores (start) | 87 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 129 |
| Sample Rate | 2.15/sec |
| Health Score | 134% |
| Threads | 8 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 87-96 cores)</summary>

```
1797420637 87
1797420642 87
1797420647 87
1797420652 87
1797420657 87
1797420663 96
1797420668 96
1797420673 96
1797420678 96
1797420683 96
1797420688 96
1797420693 96
1797420698 96
1797420703 96
1797420708 96
1797420713 96
1797420718 96
1797420723 96
1797420728 96
1797420733 96
```
</details>

---

