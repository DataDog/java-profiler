---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 05:55:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 61-66 cores)</summary>

```
1796208697 63
1796208702 63
1796208707 63
1796208712 63
1796208717 63
1796208722 63
1796208727 63
1796208732 63
1796208737 63
1796208742 63
1796208747 63
1796208752 61
1796208757 61
1796208762 61
1796208767 61
1796208772 61
1796208777 61
1796208782 61
1796208787 61
1796208792 61
```
</details>

---

