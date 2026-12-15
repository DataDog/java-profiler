---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 10:34:07 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 12 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 8 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (3 unique values: 57-61 cores)</summary>

```
1797348648 61
1797348653 61
1797348658 61
1797348663 61
1797348668 59
1797348673 59
1797348678 59
1797348683 59
1797348688 59
1797348693 59
1797348698 61
1797348703 61
1797348708 57
1797348713 57
1797348718 57
1797348723 57
1797348728 57
1797348733 57
1797348738 57
1797348743 57
```
</details>

---

