---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 10:49:12 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 64-73 cores)</summary>

```
1797003673 66
1797003678 66
1797003683 64
1797003688 64
1797003693 64
1797003698 64
1797003703 64
1797003708 64
1797003713 64
1797003718 64
1797003723 64
1797003728 64
1797003733 64
1797003738 64
1797003743 64
1797003748 64
1797003753 64
1797003758 64
1797003763 64
1797003768 64
```
</details>

---

