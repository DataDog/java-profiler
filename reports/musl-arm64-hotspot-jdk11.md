---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 11:02:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 8 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (3 unique values: 48-59 cores)</summary>

```
1797436678 54
1797436683 54
1797436688 59
1797436693 59
1797436698 59
1797436703 59
1797436708 59
1797436713 59
1797436718 59
1797436723 59
1797436728 59
1797436733 59
1797436738 59
1797436743 59
1797436748 59
1797436753 59
1797436758 59
1797436763 59
1797436768 59
1797436773 59
```
</details>

---

