---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 21:22:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 11 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796782768 30
1796782773 30
1796782778 30
1796782783 30
1796782788 30
1796782793 30
1796782798 30
1796782803 30
1796782808 30
1796782813 30
1796782818 30
1796782823 30
1796782828 30
1796782833 30
1796782838 30
1796782843 30
1796782848 30
1796782853 30
1796782858 30
1796782863 30
```
</details>

---

