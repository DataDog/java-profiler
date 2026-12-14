---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:39:32 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 81-90 cores)</summary>

```
1797269702 83
1797269707 85
1797269712 85
1797269717 87
1797269722 87
1797269727 81
1797269732 81
1797269737 81
1797269742 90
1797269747 90
1797269752 90
1797269757 90
1797269762 90
1797269767 90
1797269772 90
1797269777 90
1797269782 90
1797269787 90
1797269792 90
1797269797 90
```
</details>

---

