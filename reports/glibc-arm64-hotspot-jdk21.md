---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 10:34:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 49-64 cores)</summary>

```
1797348648 54
1797348653 59
1797348658 59
1797348663 59
1797348668 54
1797348673 54
1797348678 54
1797348683 54
1797348688 54
1797348693 54
1797348698 54
1797348703 49
1797348708 49
1797348713 54
1797348718 54
1797348723 54
1797348728 54
1797348733 54
1797348738 59
1797348743 59
```
</details>

---

