---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 16:04:46 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 11 |
| Allocations | 35 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 38-64 cores)</summary>

```
1796763638 40
1796763643 40
1796763648 40
1796763653 40
1796763658 38
1796763663 38
1796763668 38
1796763673 55
1796763678 55
1796763683 55
1796763688 55
1796763693 55
1796763698 55
1796763703 64
1796763708 64
1796763713 64
1796763718 64
1796763723 64
1796763728 64
1796763733 64
```
</details>

---

