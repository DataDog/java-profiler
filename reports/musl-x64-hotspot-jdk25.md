---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 11:16:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 62 |
| Sample Rate | 1.03/sec |
| Health Score | 64% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 60-69 cores)</summary>

```
1797955797 60
1797955802 60
1797955807 69
1797955812 69
1797955817 69
1797955822 69
1797955827 69
1797955832 69
1797955837 69
1797955842 69
1797955847 69
1797955852 69
1797955857 69
1797955863 69
1797955868 69
1797955873 69
1797955878 69
1797955883 69
1797955888 69
1797955893 69
```
</details>

---

