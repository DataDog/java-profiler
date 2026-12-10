---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 15:37:44 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 149 |
| Sample Rate | 2.48/sec |
| Health Score | 155% |
| Threads | 14 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 49-59 cores)</summary>

```
1796934764 49
1796934769 49
1796934774 49
1796934779 59
1796934784 59
1796934789 59
1796934794 59
1796934799 59
1796934804 59
1796934809 59
1796934814 59
1796934819 59
1796934824 59
1796934829 59
1796934834 57
1796934839 57
1796934844 57
1796934849 57
1796934854 57
1796934859 57
```
</details>

---

