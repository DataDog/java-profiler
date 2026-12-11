---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 04:23:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 168 |
| Sample Rate | 2.80/sec |
| Health Score | 175% |
| Threads | 11 |
| Allocations | 40 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 60 |
| Sample Rate | 1.00/sec |
| Health Score | 62% |
| Threads | 12 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 37-42 cores)</summary>

```
1796980731 42
1796980736 42
1796980741 42
1796980746 42
1796980751 42
1796980756 42
1796980761 42
1796980766 42
1796980771 42
1796980776 42
1796980781 42
1796980786 42
1796980791 42
1796980796 42
1796980801 42
1796980806 42
1796980811 42
1796980816 42
1796980821 42
1796980826 42
```
</details>

---

