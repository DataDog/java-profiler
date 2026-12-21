---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 06:35:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 8 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (3 unique values: 42-64 cores)</summary>

```
1797852677 42
1797852682 42
1797852687 42
1797852692 42
1797852697 42
1797852702 42
1797852707 42
1797852712 42
1797852717 42
1797852722 42
1797852727 42
1797852732 47
1797852737 47
1797852742 47
1797852747 47
1797852752 47
1797852757 47
1797852762 47
1797852767 47
1797852772 47
```
</details>

---

